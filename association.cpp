#include "association.h"

#include "garden.h"

#include <ostream>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
// Sum of the reserves of all plots of the garden's gardeners. A plot shared
// by several gardeners of this garden is counted only once.
long long water_supply(const Garden& garden) {
  std::set<unsigned> counted_plots;
  long long supply = 0;
  for (const auto& gardener_entry : garden.get_gardeners()) {
    for (const auto& plot_entry : gardener_entry.second->get_plots()) {
      if (counted_plots.insert(plot_entry.first).second) {
        supply += plot_entry.second->get_reserve();
      }
    }
  }
  return supply;
}
}  // namespace

Association::Association(std::string name) {
  if (name.empty()) {
    throw std::runtime_error{"Association name must not be empty"};
  }
  this->name = std::move(name);
}

bool Association::create_garden(std::string name) {
  if (garden) {
    return false;
  }
  // If the Garden constructor throws, garden stays empty.
  garden = std::make_unique<Garden>(std::move(name));
  return true;
}

bool Association::transfer_garden(Association& target) {
  if (&target == this || !garden || target.garden) {
    return false;
  }
  // The same Garden object changes owner; this association is left empty.
  target.garden = std::move(garden);
  return true;
}

const std::map<unsigned, std::shared_ptr<Gardener>>&
Association::get_gardeners() const {
  return owned_garden().get_gardeners();
}

unsigned Association::create_gardener(std::string name, std::string plot_name,
                                      int capacity, int reserve,
                                      Plot_Type type, int overhead) {
  return owned_garden().create_gardener(std::move(name), std::move(plot_name),
                                        capacity, reserve, type, overhead);
}

bool Association::remove_gardener(unsigned id) {
  return owned_garden().remove_gardener(id);
}

bool Association::swap_gardens(
    const std::vector<std::shared_ptr<Association>>& associations) {
  std::shared_ptr<Association> smallest;
  std::shared_ptr<Association> largest;
  long long smallest_supply = 0;
  long long largest_supply = 0;
  for (const auto& association : associations) {
    if (!association || !association->garden) {
      continue;  // Null pointers and associations without a garden.
    }
    const long long supply = water_supply(*association->garden);
    // Strict comparisons keep the first matching association on ties.
    if (!smallest || supply < smallest_supply) {
      smallest = association;
      smallest_supply = supply;
    }
    if (!largest || supply > largest_supply) {
      largest = association;
      largest_supply = supply;
    }
  }
  if (!smallest || smallest == largest) {
    return false;  // No suitable association, or both picks are the same.
  }
  // The same Garden objects change owners; nothing is copied.
  smallest->garden.swap(largest->garden);
  return true;
}

Garden& Association::owned_garden() {
  if (!garden) {
    throw std::runtime_error{"The association owns no garden"};
  }
  return *garden;
}

const Garden& Association::owned_garden() const {
  if (!garden) {
    throw std::runtime_error{"The association owns no garden"};
  }
  return *garden;
}

std::ostream& operator<<(std::ostream& out, const Association& association) {
  out << '[' << association.name;
  if (association.garden) {
    out << ", " << *association.garden;
  }
  return out << ']';
}
