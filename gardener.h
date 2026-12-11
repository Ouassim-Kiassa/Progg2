#ifndef GARDENER_H
#define GARDENER_H

#include "plot.h"

#include <iosfwd>
#include <map>
#include <memory>
#include <string>

class Gardener : public std::enable_shared_from_this<Gardener> {
 public:
  explicit Gardener(std::string name);
  // Declaring the copy operations suppresses the implicit move operations,
  // so a gardener can be neither copied nor moved.
  Gardener(const Gardener&) = delete;
  Gardener& operator=(const Gardener&) = delete;

  unsigned get_id() const;
  const std::string& get_name() const;
  const std::map<unsigned, std::shared_ptr<Plot>>& get_plots() const;
  unsigned create_plot(std::string name, int capacity, int reserve,
                       Plot_Type type = Plot_Type::OPEN, int overhead = 0);
  int total_water() const;
  bool share_plot(unsigned plot_id, std::shared_ptr<Gardener> gardener);
  bool transfer_water(int amount, unsigned source_id,
                      std::shared_ptr<Gardener> target, unsigned target_id);

  // Registration helpers used by Plot. They only bring this gardener's map
  // in line with the plot's own record, so they cannot create or break a
  // link on their own.
  // Adds plot if it lists this gardener as a live responsible gardener.
  bool register_plot(const std::shared_ptr<Plot>& plot);
  // Removes the plot with this ID if it no longer lists this gardener.
  bool unregister_plot(unsigned plot_id);

 private:
  unsigned id;
  std::string name;
  std::map<unsigned, std::shared_ptr<Plot>> plots;
  static unsigned next_id;
};

std::ostream& operator<<(std::ostream& out, const Gardener& gardener);

#endif
