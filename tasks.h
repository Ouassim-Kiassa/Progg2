#ifndef TASKS_H
#define TASKS_H

// Header-only: the build command compiles no tasks.cpp, so the function is
// inline and the class defines its member functions in the class body.

#include "gardener.h"
#include "plot.h"

#include <memory>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

// Aufgabe 1: for every live plot with exactly one live gardener, visited in
// reverse order, creates a new Open_Plot with the same name and capacity,
// capacity - reserve as its reserve and new_gardener as its only gardener.
// Returns the sum of the original reserves of those plots and the new plots.
inline std::pair<unsigned, std::vector<std::shared_ptr<Plot>>> task1(
    const std::vector<std::weak_ptr<Plot>>& plots,
    std::shared_ptr<Gardener> new_gardener) {
  if (!new_gardener) {
    return {0, {}};
  }
  unsigned original_reserves = 0;
  std::vector<std::shared_ptr<Plot>> new_plots;
  for (auto entry = plots.rbegin(); entry != plots.rend(); ++entry) {
    const std::shared_ptr<Plot> plot = entry->lock();
    if (!plot || plot->gardener_count() != 1) {
      continue;  // Expired, or not exactly one live gardener.
    }
    original_reserves += static_cast<unsigned>(plot->get_reserve());
    // Built directly, so the new plot records new_gardener but is not
    // entered into new_gardener's plot map.
    new_plots.push_back(std::make_shared<Open_Plot>(
        plot->get_name(), plot->get_capacity(),
        plot->get_capacity() - plot->get_reserve(), new_gardener));
  }
  return {original_reserves, std::move(new_plots)};
}

// Aufgabe 4: moves `amount` units from each distinct live source plot into
// the target plot. Holds only weak references, so it keeps nothing alive.
class Water_Collector {
 public:
  Water_Collector(const std::vector<std::weak_ptr<Plot>>& plots,
                  std::shared_ptr<Plot> target, int amount)
      : plots{plots}, target{target}, amount{amount} {
    if (amount <= 0) {
      throw std::runtime_error{"Collected amount must be positive"};
    }
  }

  unsigned collect() const {
    const std::shared_ptr<Plot> destination = target.lock();
    if (!destination) {
      return 0;  // No target was given, or it has expired.
    }
    std::set<unsigned> considered;  // Each distinct source once per call.
    unsigned transfers = 0;
    for (const auto& entry : plots) {
      const std::shared_ptr<Plot> source = entry.lock();
      if (!source || source == destination ||
          !considered.insert(source->get_id()).second) {
        continue;  // Expired, the target itself, or already considered.
      }
      // Both conditions are checked before either reserve changes.
      if (source->get_reserve() < amount ||
          destination->get_capacity() - destination->get_reserve() < amount) {
        continue;
      }
      // A transfer, not watering: the qualified call bypasses overrides
      // such as the greenhouse overhead or a watering limit.
      source->Plot::water(amount);
      destination->refill(amount);
      ++transfers;
    }
    return transfers;
  }

 private:
  std::vector<std::weak_ptr<Plot>> plots;
  std::weak_ptr<Plot> target;
  int amount;
};

#endif
