#ifndef GARDEN_H
#define GARDEN_H

#include "gardener.h"
#include "plot.h"

#include <iosfwd>
#include <map>
#include <memory>
#include <string>

class Garden {
 public:
  explicit Garden(std::string name);

  const std::map<unsigned, std::shared_ptr<Gardener>>& get_gardeners() const;
  unsigned create_gardener(std::string name, std::string plot_name,
                           int capacity, int reserve,
                           Plot_Type type = Plot_Type::OPEN, int overhead = 0);
  bool remove_gardener(unsigned id);

  friend std::ostream& operator<<(std::ostream& out, const Garden& garden);

 private:
  std::string name;
  std::map<unsigned, std::shared_ptr<Gardener>> gardeners;
};

std::ostream& operator<<(std::ostream& out, const Garden& garden);

#endif
