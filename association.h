#ifndef ASSOCIATION_H
#define ASSOCIATION_H

#include "garden.h"
#include "gardener.h"
#include "plot.h"

#include <iosfwd>
#include <map>
#include <memory>
#include <string>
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
  // the largest water supply.
  static bool swap_gardens(
      const std::vector<std::shared_ptr<Association>>& associations);

  friend std::ostream& operator<<(std::ostream& out,
                                  const Association& association);

 private:
  // The owned garden; throws std::runtime_error if there is none.
  Garden& owned_garden();
  const Garden& owned_garden() const;
  // Aufgabe 2: total reserve of the owned garden's distinct plots.
  int water_supply() const;

  std::string name;
  std::unique_ptr<Garden> garden;
};

std::ostream& operator<<(std::ostream& out, const Association& association);

#endif
