#include "association.h"

#include "garden.h"
#include "gardener.h"
#include "plot.h"

#include <map>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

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
  // The two picks share ownership with the vector's entries. Only a
  // strictly smaller or larger supply replaces a pick, so ties keep the
  // first association.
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

int Association::water_supply() const {
  // Merge every gardener's plot map into one map keyed by plot ID. A plot
  // shared by several gardeners of this garden has a single ID, so it is
  // stored, and counted, only once.
  std::map<unsigned, std::shared_ptr<Plot>> plots;
  for (const auto& gardener : owned_garden().get_gardeners()) {
    const auto& gardener_plots = gardener.second->get_plots();
    plots.insert(gardener_plots.begin(), gardener_plots.end());
  }
  int supply = 0;
  for (const auto& plot : plots) {
    supply += plot.second->get_reserve();
  }
  return supply;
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
