#ifndef ASSOCIATION_H
#define ASSOCIATION_H

#include "garden.h"
#include "gardener.h"
#include "plot.h"

#include <iosfwd>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class Association {
 public:
  explicit Association(std::string name);

  bool create_garden(std::string name);
  bool transfer_garden(Association& target);
  const std::map<unsigned, std::shared_ptr<Gardener>>& get_gardeners() const;
  unsigned create_gardener(std::string name, std::string plot_name,
                           int capacity, int reserve,
                           Plot_Type type = Plot_Type::OPEN, int overhead = 0);
  bool remove_gardener(unsigned id);

  // Aufgabe 2: swaps the gardens of the associations with the smallest and
  // the largest water supply. Defined in the header (implicitly inline), so
  // it is compiled into every program that calls it and does not depend on
  // association.cpp.
  static bool swap_gardens(
      const std::vector<std::shared_ptr<Association>>& associations) {
    // The picks share ownership with the vector's entries. Only a strictly
    // smaller or larger supply replaces a pick, so ties keep the first one.
    std::shared_ptr<Association> driest;
    std::shared_ptr<Association> wettest;
    int lowest_supply = 0;
    int highest_supply = 0;
    for (const std::shared_ptr<Association>& association : associations) {
      if (!association || !association->garden) {
        continue;  // Null pointers and associations without a garden.
      }
      const int supply = association->water_supply();
      if (!driest || supply < lowest_supply) {
        driest = association;
        lowest_supply = supply;
      }
      if (!wettest || supply > highest_supply) {
        wettest = association;
        highest_supply = supply;
      }
    }
    if (!driest || driest == wettest) {
      return false;  // No suitable association, or both picks are the same.
    }
    // Exchange exclusive ownership with std::move: the Garden objects, with
    // their gardeners and plots, change owners without being copied.
    std::unique_ptr<Garden> driest_garden = std::move(driest->garden);
    driest->garden = std::move(wettest->garden);
    wettest->garden = std::move(driest_garden);
    return true;
  }

  friend std::ostream& operator<<(std::ostream& out,
                                  const Association& association);

 private:
  // The owned garden; throws std::runtime_error if there is none.
  Garden& owned_garden();
  const Garden& owned_garden() const;

  // Aufgabe 2 helper; requires a garden. Every gardener's plot map is merged
  // into one map keyed by plot ID, so a plot shared by several gardeners of
  // this garden is stored, and counted, only once.
  int water_supply() const {
    std::map<unsigned, std::shared_ptr<Plot>> plots;
    for (const auto& gardener : garden->get_gardeners()) {
      const auto& gardener_plots = gardener.second->get_plots();
      plots.insert(gardener_plots.begin(), gardener_plots.end());
    }
    int supply = 0;
    for (const auto& plot : plots) {
      supply += plot.second->get_reserve();
    }
    return supply;
  }

  std::string name;
  std::unique_ptr<Garden> garden;
};

std::ostream& operator<<(std::ostream& out, const Association& association);

#endif
