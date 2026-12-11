#include "association.h"

#include "garden.h"

#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>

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
