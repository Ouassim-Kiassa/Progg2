#ifndef PLOT_H
#define PLOT_H

#include <iosfwd>
#include <map>
#include <memory>
#include <string>

class Gardener;

enum class Plot_Type { OPEN, GREENHOUSE };

std::ostream& operator<<(std::ostream& out, Plot_Type type);

// Abstract base of all plots. Gardeners own plots through std::shared_ptr;
// a plot refers back to its responsible gardeners only through
// std::weak_ptr, so there is no strong ownership cycle.
class Plot : public std::enable_shared_from_this<Plot> {
 public:
  Plot(std::string name, int capacity, int reserve,
       std::shared_ptr<Gardener> gardener);
  // Declaring the copy operations suppresses the implicit move operations,
  // so a plot can be neither copied nor moved.
  Plot(const Plot&) = delete;
  Plot& operator=(const Plot&) = delete;
  virtual ~Plot() = default;

  unsigned get_id() const;
  const std::string& get_name() const;
  int get_capacity() const;
  int get_reserve() const;
  virtual int water(int amount);
  int refill(int amount);
  unsigned gardener_count() const;
  bool share_plot(std::shared_ptr<Gardener> gardener);
  bool remove_gardener(unsigned gardener_id);
  virtual std::string additional_output() const = 0;

  // Helpers used by Gardener.
  // True if a live gardener with this ID is responsible for the plot.
  bool has_gardener(unsigned gardener_id) const;
  // Moves amount units into destination without any watering overhead.
  // Throws std::runtime_error for a nonpositive amount or when destination
  // is this plot; returns false, changing nothing, when this plot lacks the
  // water or destination lacks the space.
  bool transfer_water_to(Plot& destination, int amount);

  friend std::ostream& operator<<(std::ostream& out, const Plot& plot);

 private:
  unsigned id;
  std::string name;
  int capacity;
  int reserve;
  std::map<unsigned, std::weak_ptr<Gardener>> gardeners;
  static unsigned next_id;
};

std::ostream& operator<<(std::ostream& out, const Plot& plot);

class Open_Plot : public Plot {
 public:
  Open_Plot(std::string name, int capacity, int reserve,
            std::shared_ptr<Gardener> gardener);
  ~Open_Plot() override = default;

  std::string additional_output() const override;
};

class Greenhouse_Plot : public Plot {
 public:
  Greenhouse_Plot(std::string name, int capacity, int reserve,
                  std::shared_ptr<Gardener> gardener, int overhead);
  ~Greenhouse_Plot() override = default;

  int water(int amount) override;
  std::string additional_output() const override;

 private:
  int overhead;
};

// Aufgabe 3: an open plot with a per-object watering budget. Only
// successful watering uses it up; refilling does not restore it.
class Watering_Limit_Plot : public Open_Plot {
 public:
  Watering_Limit_Plot(std::string name, int capacity, int reserve,
                      std::shared_ptr<Gardener> gardener, int limit);

  int water(int amount) override;
  std::string additional_output() const override;

 private:
  int remaining_limit;
};

#endif
