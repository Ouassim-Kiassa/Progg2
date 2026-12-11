#include "gardener.h"

#include "plot.h"

#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
std::shared_ptr<Plot> make_plot(std::string name, int capacity, int reserve,
                                Plot_Type type, int overhead,
                                std::shared_ptr<Gardener> gardener) {
  switch (type) {
    case Plot_Type::OPEN:  // The overhead is ignored entirely.
      return std::make_shared<Open_Plot>(std::move(name), capacity, reserve,
                                         std::move(gardener));
    case Plot_Type::GREENHOUSE:
      return std::make_shared<Greenhouse_Plot>(
          std::move(name), capacity, reserve, std::move(gardener), overhead);
  }
  throw std::runtime_error{"Unknown plot type"};
}
}  // namespace

unsigned Gardener::next_id = 0;

Gardener::Gardener(std::string name) {
  if (name.empty()) {
    throw std::runtime_error{"Gardener name must not be empty"};
  }
  this->name = std::move(name);
  // Committed last, so a failed construction never consumes an ID.
  id = next_id++;
}

unsigned Gardener::get_id() const { return id; }

const std::string& Gardener::get_name() const { return name; }

const std::map<unsigned, std::shared_ptr<Plot>>& Gardener::get_plots() const {
  return plots;
}

unsigned Gardener::create_plot(std::string name, int capacity, int reserve,
                               Plot_Type type, int overhead) {
  // Requires this gardener to be owned by a shared_ptr already; otherwise
  // shared_from_this() throws std::bad_weak_ptr before any plot is built.
  std::shared_ptr<Plot> plot = make_plot(std::move(name), capacity, reserve,
                                         type, overhead, shared_from_this());
  // The plot recorded this gardener in its constructor; now that it is
  // owned by a shared_ptr, register it on this side too. If construction
  // threw, the exception propagates and the map is unchanged.
  const unsigned plot_id = plot->get_id();
  plots.emplace(plot_id, std::move(plot));
  return plot_id;
}

int Gardener::total_water() const {
  int total = 0;
  for (const auto& entry : plots) {
    // A shared plot contributes its full reserve to every gardener.
    total += entry.second->get_reserve();
  }
  return total;
}

bool Gardener::share_plot(unsigned plot_id, std::shared_ptr<Gardener> gardener) {
  const auto entry = plots.find(plot_id);
  if (entry == plots.end()) {
    return false;
  }
  return entry->second->share_plot(std::move(gardener));
}

bool Gardener::transfer_water(int amount, unsigned source_id,
                              std::shared_ptr<Gardener> target,
                              unsigned target_id) {
  // These two errors take priority over every other failure.
  if (amount <= 0) {
    throw std::runtime_error{"Transfer amount must be positive"};
  }
  if (source_id == target_id) {
    throw std::runtime_error{"Source and target plots must differ"};
  }
  if (!target) {
    return false;
  }
  const auto source = plots.find(source_id);
  const auto destination = target->plots.find(target_id);
  if (source == plots.end() || destination == target->plots.end()) {
    return false;
  }
  // Checks reserve and space before changing either plot. Transfers do not
  // water, so no greenhouse overhead applies at either end.
  return source->second->transfer_water_to(*destination->second, amount);
}

bool Gardener::register_plot(const std::shared_ptr<Plot>& plot) {
  if (!plot || !plot->has_gardener(id)) {
    return false;
  }
  plots.emplace(plot->get_id(), plot);
  return true;
}

bool Gardener::unregister_plot(unsigned plot_id) {
  const auto entry = plots.find(plot_id);
  if (entry == plots.end() || entry->second->has_gardener(id)) {
    return false;
  }
  plots.erase(entry);
  return true;
}

std::ostream& operator<<(std::ostream& out, const Gardener& gardener) {
  out << '[' << gardener.get_name() << ", {";
  const char* separator = "";
  for (const auto& entry : gardener.get_plots()) {
    // Only a summary of each plot, never the plot's full output.
    const Plot& plot = *entry.second;
    out << separator << '[' << plot.get_name() << ", "
        << plot.gardener_count() << ']';
    separator = ", ";
  }
  return out << "}, " << gardener.total_water() << ']';
}
