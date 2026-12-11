#include "plot.h"

#include "gardener.h"

#include <algorithm>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
constexpr int min_capacity = 1;
constexpr int max_capacity = 10000;

const char* type_name(Plot_Type type) {
  switch (type) {
    case Plot_Type::OPEN:
      return "Open";
    case Plot_Type::GREENHOUSE:
      return "Greenhouse";
  }
  return "";  // Unreachable: only the two enumerators are used.
}

// Checks that a greenhouse overhead lies in [1, capacity] and returns the
// capacity unchanged. Greenhouse_Plot calls this while evaluating the
// arguments of its Plot base initializer, i.e. before the Plot constructor
// runs, so an invalid overhead is rejected before any plot ID is committed.
int capacity_for_overhead(int capacity, int overhead) {
  if (overhead < 1 || overhead > capacity) {
    throw std::runtime_error{"Greenhouse overhead must be in [1, capacity]"};
  }
  return capacity;
}
}  // namespace

unsigned Plot::next_id = 0;

std::ostream& operator<<(std::ostream& out, Plot_Type type) {
  return out << type_name(type);
}

// ---------------------------------------------------------------- Plot

Plot::Plot(std::string name, int capacity, int reserve,
           std::shared_ptr<Gardener> gardener) {
  if (name.empty()) {
    throw std::runtime_error{"Plot name must not be empty"};
  }
  if (capacity < min_capacity || capacity > max_capacity) {
    throw std::runtime_error{"Plot capacity must be in [1, 10000]"};
  }
  if (reserve < 0 || reserve > capacity) {
    throw std::runtime_error{"Plot reserve must be in [0, capacity]"};
  }
  if (!gardener) {
    throw std::runtime_error{"A plot needs a non-null initial gardener"};
  }
  this->name = std::move(name);
  this->capacity = capacity;
  this->reserve = reserve;
  // Only a weak reference: the gardener registers the plot in its own map
  // once the plot is owned by a shared_ptr (Gardener::create_plot).
  gardeners.emplace(gardener->get_id(), gardener);
  // Committed last, so a failed construction never consumes an ID.
  id = next_id++;
}

unsigned Plot::get_id() const { return id; }

const std::string& Plot::get_name() const { return name; }

int Plot::get_capacity() const { return capacity; }

int Plot::get_reserve() const { return reserve; }

int Plot::water(int amount) {
  if (amount <= 0) {
    throw std::runtime_error{"Watering amount must be positive"};
  }
  if (amount > reserve) {
    throw std::runtime_error{"Insufficient water reserve"};
  }
  reserve -= amount;
  return reserve;
}

int Plot::refill(int amount) {
  if (amount <= 0) {
    throw std::runtime_error{"Refill amount must be positive"};
  }
  // capacity - reserve lies in [0, capacity]: no overflow, unlike
  // reserve + amount for a huge amount.
  if (amount > capacity - reserve) {
    throw std::runtime_error{"Refill would exceed the plot's capacity"};
  }
  reserve += amount;
  return reserve;
}

unsigned Plot::gardener_count() const {
  return static_cast<unsigned>(
      std::count_if(gardeners.begin(), gardeners.end(),
                    [](const auto& entry) { return !entry.second.expired(); }));
}

bool Plot::has_gardener(unsigned gardener_id) const {
  const auto entry = gardeners.find(gardener_id);
  return entry != gardeners.end() && !entry->second.expired();
}

bool Plot::share_plot(std::shared_ptr<Gardener> gardener) {
  if (!gardener || has_gardener(gardener->get_id())) {
    return false;
  }
  // Requires this plot to be owned by a shared_ptr already; otherwise
  // shared_from_this() throws std::bad_weak_ptr before anything changes.
  const std::shared_ptr<Plot> self = shared_from_this();
  // insert_or_assign also replaces a stale (expired) entry for this ID.
  gardeners.insert_or_assign(gardener->get_id(), gardener);
  gardener->register_plot(self);
  return true;
}

bool Plot::remove_gardener(unsigned gardener_id) {
  const auto entry = gardeners.find(gardener_id);
  if (entry == gardeners.end()) {
    return false;
  }
  const std::shared_ptr<Gardener> gardener = entry->second.lock();
  if (!gardener) {
    gardeners.erase(entry);  // Clean up the expired reference.
    return false;
  }
  if (gardener_count() == 1) {
    return false;  // Never detach the last live gardener.
  }
  // The gardener's map might hold the last strong reference to this plot;
  // keep the plot alive until this function has finished.
  const std::shared_ptr<Plot> self = weak_from_this().lock();
  gardeners.erase(entry);
  gardener->unregister_plot(id);
  return true;
}

bool Plot::transfer_water_to(Plot& destination, int amount) {
  if (amount <= 0) {
    throw std::runtime_error{"Transfer amount must be positive"};
  }
  if (&destination == this) {
    throw std::runtime_error{"Cannot transfer water within the same plot"};
  }
  // Both right-hand sides are differences of values in [0, 10000].
  if (amount > reserve ||
      amount > destination.capacity - destination.reserve) {
    return false;
  }
  reserve -= amount;
  destination.reserve += amount;
  return true;
}

std::ostream& operator<<(std::ostream& out, const Plot& plot) {
  out << '[' << plot.name << ", " << plot.additional_output() << ", "
      << plot.reserve << ", " << plot.capacity << ", {";
  const char* separator = "";
  for (const auto& entry : plot.gardeners) {
    // Expired references are skipped. Only a summary of each gardener is
    // printed, never the gardener's full output.
    if (const std::shared_ptr<Gardener> gardener = entry.second.lock()) {
      out << separator << '[' << gardener->get_name() << ", "
          << gardener->total_water() << ']';
      separator = ", ";
    }
  }
  return out << "}, " << plot.gardener_count() << ']';
}

// ----------------------------------------------------------- Open_Plot

Open_Plot::Open_Plot(std::string name, int capacity, int reserve,
                     std::shared_ptr<Gardener> gardener)
    : Plot{std::move(name), capacity, reserve, std::move(gardener)} {}

std::string Open_Plot::additional_output() const {
  return type_name(Plot_Type::OPEN);
}

// ----------------------------------------------------- Greenhouse_Plot

Greenhouse_Plot::Greenhouse_Plot(std::string name, int capacity, int reserve,
                                 std::shared_ptr<Gardener> gardener,
                                 int overhead)
    : Plot{std::move(name), capacity_for_overhead(capacity, overhead), reserve,
           std::move(gardener)},
      overhead{overhead} {}

int Greenhouse_Plot::water(int amount) {
  if (amount <= 0) {
    throw std::runtime_error{"Watering amount must be positive"};
  }
  // Compare against reserve - overhead instead of computing
  // amount + overhead, which could overflow for a huge amount.
  if (amount > get_reserve() - overhead) {
    throw std::runtime_error{
        "Insufficient water reserve for the amount plus greenhouse overhead"};
  }
  return Plot::water(amount + overhead);
}

std::string Greenhouse_Plot::additional_output() const {
  return std::string{type_name(Plot_Type::GREENHOUSE)} + ", " +
         std::to_string(overhead);
}

// ------------------------------------------------- Watering_Limit_Plot

Watering_Limit_Plot::Watering_Limit_Plot(std::string name, int capacity,
                                         int reserve,
                                         std::shared_ptr<Gardener> gardener,
                                         int limit)
    : Open_Plot{std::move(name), capacity, reserve, std::move(gardener)},
      remaining_limit{limit} {
  // Checked after the base class, so a failed construction may consume a
  // plot ID; the task explicitly allows that for this class.
  if (limit <= 0) {
    throw std::runtime_error{"Watering limit must be positive"};
  }
}

int Watering_Limit_Plot::water(int amount) {
  if (amount <= 0) {
    throw std::runtime_error{"Watering amount must be positive"};
  }
  if (amount > remaining_limit) {
    throw std::runtime_error{"Watering amount exceeds the remaining limit"};
  }
  // Throws without changing anything if the reserve is insufficient, so the
  // limit is only used up after the parent's watering has succeeded.
  const int new_reserve = Open_Plot::water(amount);
  remaining_limit -= amount;
  return new_reserve;
}

std::string Watering_Limit_Plot::additional_output() const {
  return "Watering Limit, " + std::to_string(remaining_limit);
}
