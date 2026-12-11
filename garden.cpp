#include "garden.h"

#include "gardener.h"

#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>

Garden::Garden(std::string name) {
  if (name.empty()) {
    throw std::runtime_error{"Garden name must not be empty"};
  }
  this->name = std::move(name);
}

const std::map<unsigned, std::shared_ptr<Gardener>>& Garden::get_gardeners()
    const {
  return gardeners;
}

unsigned Garden::create_gardener(std::string name, std::string plot_name,
                                 int capacity, int reserve, Plot_Type type,
                                 int overhead) {
  auto gardener = std::make_shared<Gardener>(std::move(name));
  gardener->create_plot(std::move(plot_name), capacity, reserve, type,
                        overhead);
  // Published only after the gardener and its plot exist and are registered
  // with each other; if either constructor threw, the map is unchanged.
  const unsigned id = gardener->get_id();
  gardeners.emplace(id, std::move(gardener));
  return id;
}

bool Garden::remove_gardener(unsigned id) {
  // Releases only the garden's reference; a gardener retained elsewhere
  // stays alive and keeps its plots.
  return gardeners.erase(id) > 0;
}

std::ostream& operator<<(std::ostream& out, const Garden& garden) {
  out << '[' << garden.name << ", {";
  const char* separator = "";
  for (const auto& entry : garden.gardeners) {
    out << separator << *entry.second;
    separator = ", ";
  }
  return out << "}]";
}
