// Tests for the extra tasks (Aufgaben 1-4). Build from the repository root:
// clang++ -std=c++17 -Wall -Wextra -Wpedantic tests/extra_tasks_test.cpp plot.cpp gardener.cpp garden.cpp association.cpp -o extra_tasks_tests
#include "../association.h"
#include "../garden.h"
#include "../gardener.h"
#include "../plot.h"
#include "../tasks.h"

#include <climits>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include <vector>

namespace {
int passed = 0;
int failed = 0;

void check(bool condition, const std::string& description) {
  std::cout << (condition ? "  [PASS] " : "  [FAIL] ") << description << '\n';
  condition ? ++passed : ++failed;
}

template <typename Action>
bool throws_runtime(Action action) {
  try {
    action();
  } catch (const std::runtime_error&) {
    return true;
  } catch (...) {
    return false;
  }
  return false;
}

template <typename T>
std::string printed(const T& value) {
  std::ostringstream out;
  out << value;
  return out.str();
}

template <typename Action>
void section(const std::string& title, Action action) {
  std::cout << "\n--- " << title << " ---\n";
  try {
    action();
  } catch (const std::exception& error) {
    check(false, std::string("Unexpected exception: ") + error.what());
  } catch (...) {
    check(false, "Unexpected nonstandard exception");
  }
}

static_assert(std::is_base_of_v<Open_Plot, Watering_Limit_Plot> &&
              std::is_convertible_v<Watering_Limit_Plot*, Open_Plot*>,
              "Watering_Limit_Plot inherits publicly from Open_Plot");
static_assert(!std::is_copy_constructible_v<Watering_Limit_Plot> &&
              !std::is_move_constructible_v<Watering_Limit_Plot>);

// A plot kept alive externally after its only gardener is gone (count 0).
std::shared_ptr<Plot> orphan_plot(const std::string& name, int capacity,
                                  int reserve) {
  auto ghost = std::make_shared<Gardener>("Ghost");
  const auto id = ghost->create_plot(name, capacity, reserve);
  return ghost->get_plots().at(id);
}

std::weak_ptr<Plot> expired_plot() {
  auto ghost = std::make_shared<Gardener>("Ghost");
  const auto id = ghost->create_plot("Gone", 5, 1);
  return ghost->get_plots().at(id);
}

// An association whose garden has one gardener with one plot.
std::shared_ptr<Association> association_with(const std::string& name,
                                               int reserve) {
  auto association = std::make_shared<Association>(name);
  association->create_garden(name + " garden");
  association->create_gardener(name + " gardener", name + " plot", 100,
                               reserve);
  return association;
}

void task1_tests() {
  auto anna = std::make_shared<Gardener>("Anna");
  auto bob = std::make_shared<Gardener>("Bob");
  auto newbie = std::make_shared<Gardener>("Newbie");
  const auto beans_id = anna->create_plot("Anna's beans", 20, 5);
  const auto shared_id = anna->create_plot("Shared bed", 30, 30);
  anna->share_plot(shared_id, bob);
  const auto glass_id =
      bob->create_plot("Bob's glass", 10, 4, Plot_Type::GREENHOUSE, 2);
  const auto beans = anna->get_plots().at(beans_id);
  const auto shared = anna->get_plots().at(shared_id);
  const auto glass = bob->get_plots().at(glass_id);
  const auto orphan = orphan_plot("Orphan", 8, 3);
  const std::string beans_before = printed(*beans);
  const std::string glass_before = printed(*glass);
  // Reverse order: beans(1 gardener), orphan(0), beans(1), expired,
  // shared(2), glass(1). Forward order would select glass first.
  const std::vector<std::weak_ptr<Plot>> plots{glass, shared, expired_plot(),
                                               beans, orphan, beans};

  const auto result = task1(plots, newbie);
  const auto& created = result.second;
  check(result.first == 14 && created.size() == 3,
        "Sums the original reserves 5 + 5 + 4 of the three selected entries");
  check(created.size() == 3 &&
            printed(*created[0]) ==
                "[Anna's beans, Open, 15, 20, {[Newbie, 0]}, 1]" &&
            printed(*created[1]) ==
                "[Anna's beans, Open, 15, 20, {[Newbie, 0]}, 1]" &&
            printed(*created[2]) ==
                "[Bob's glass, Open, 6, 10, {[Newbie, 0]}, 1]",
        "Reverse order; same name and capacity, reserve = capacity - reserve, "
        "Newbie as the only gardener");
  bool all_open = created.size() == 3;
  for (const auto& plot : created) {
    const Plot& object = *plot;
    all_open = all_open && typeid(object) == typeid(Open_Plot) &&
               plot->has_gardener(newbie->get_id());
  }
  check(all_open, "Every new plot is an Open_Plot, even for a greenhouse");
  check(created.size() == 3 && created[0] != created[1] &&
            created[0]->get_id() != created[1]->get_id() &&
            created[0] != beans && created[0]->get_id() != beans->get_id(),
        "A repeated plot yields distinct new objects with their own IDs");
  check(newbie->get_plots().empty() && newbie->total_water() == 0,
        "The new plots are not entered into new_gardener's map");
  check(printed(*beans) == beans_before && printed(*glass) == glass_before &&
            shared->gardener_count() == 2 && orphan->gardener_count() == 0 &&
            anna->get_plots().size() == 2 && bob->get_plots().size() == 2,
        "The original plots and gardeners are unchanged");

  const auto no_gardener = task1(plots, nullptr);
  const auto no_entries = task1({}, newbie);
  const auto all_skipped = task1({shared, orphan, expired_plot()}, newbie);
  check(no_gardener.first == 0 && no_gardener.second.empty() &&
            no_entries.first == 0 && no_entries.second.empty() &&
            all_skipped.first == 0 && all_skipped.second.empty(),
        "A null gardener, no entries or only skipped entries give {0, {}}");

  auto cleo = std::make_shared<Gardener>("Cleo");
  const auto full_id = cleo->create_plot("Full", 12, 12);
  const auto dry_id = cleo->create_plot("Dry", 7, 0);
  const auto bounds = task1(
      {cleo->get_plots().at(full_id), cleo->get_plots().at(dry_id)}, newbie);
  check(bounds.first == 12 && bounds.second.size() == 2 &&
            bounds.second[0]->get_name() == "Dry" &&
            bounds.second[0]->get_reserve() == 7 &&
            bounds.second[1]->get_name() == "Full" &&
            bounds.second[1]->get_reserve() == 0,
        "Empty and full originals map to full and empty new plots");
}

void task2_tests() {
  // X: X1's plot (30) is shared with X2, who also owns a plot (5).
  auto x = std::make_shared<Association>("X");
  x->create_garden("X garden");
  const auto x1 = x->create_gardener("X1", "X shared", 50, 30);
  const auto x2 = x->create_gardener("X2", "X own", 10, 5);
  const auto& x_gardeners = x->get_gardeners();
  x_gardeners.at(x1)->share_plot(
      x_gardeners.at(x1)->get_plots().begin()->first, x_gardeners.at(x2));
  auto y = association_with("Y", 40);
  auto z = std::make_shared<Association>("Z");
  z->create_garden("Z garden");                  // Empty garden: supply 0.
  auto w = std::make_shared<Association>("W");  // No garden: ignored.
  const auto* x_map = &x->get_gardeners();
  const auto* y_map = &y->get_gardeners();
  const auto* z_map = &z->get_gardeners();
  // Counting the shared plot twice would make X (65) the largest.
  check(Association::swap_gardens({nullptr, x, w, y, z}) &&
            &z->get_gardeners() == y_map && &y->get_gardeners() == z_map &&
            &x->get_gardeners() == x_map && printed(*w) == "[W]",
        "Smallest (empty Z, 0) and largest (Y, 40) swap; X counts its "
        "shared plot once (35)");
  check(printed(*y) == "[Y, [Z garden, {}]]" &&
            printed(*z) ==
                "[Z, [Y garden, {[Y gardener, {[Y plot, 1]}, 40]}]]",
        "The same garden objects changed owners");

  auto a = association_with("A", 10);
  auto b = association_with("B", 10);
  auto c = association_with("C", 5);
  auto d = association_with("D", 5);
  const auto* a_map = &a->get_gardeners();
  const auto* b_map = &b->get_gardeners();
  const auto* c_map = &c->get_gardeners();
  const auto* d_map = &d->get_gardeners();
  check(Association::swap_gardens({a, b, c, d}) &&
            &a->get_gardeners() == c_map && &c->get_gardeners() == a_map &&
            &b->get_gardeners() == b_map && &d->get_gardeners() == d_map,
        "Ties pick the first association for both minimum and maximum");

  auto e = association_with("E", 7);
  auto f = association_with("F", 7);
  const auto* e_map = &e->get_gardeners();
  const auto* f_map = &f->get_gardeners();
  check(!Association::swap_gardens({e, f}) &&
            !Association::swap_gardens({e}) &&
            !Association::swap_gardens({e, nullptr, e}) &&
            !Association::swap_gardens({}) &&
            !Association::swap_gardens({nullptr, w}) &&
            &e->get_gardeners() == e_map && &f->get_gardeners() == f_map,
        "Equal supplies, one candidate or no candidate return false");

  // A plot shared by gardeners of two gardens counts in both gardens.
  auto p = association_with("P", 20);
  auto q = association_with("Q", 1);
  auto r = association_with("R", 15);
  const auto p_gardener = p->get_gardeners().begin()->second;
  const auto q_gardener = q->get_gardeners().begin()->second;
  p_gardener->share_plot(p_gardener->get_plots().begin()->first, q_gardener);
  const auto* q_map = &q->get_gardeners();
  const auto* r_map = &r->get_gardeners();
  check(Association::swap_gardens({p, q, r}) && &q->get_gardeners() == r_map &&
            &r->get_gardeners() == q_map,
        "A plot shared across gardens counts in each (Q = 1 + 20 = 21)");
}

void task3_tests() {
  auto gina = std::make_shared<Gardener>("Gina");
  auto roses =
      std::make_shared<Watering_Limit_Plot>("Gina's roses", 20, 15, gina, 10);
  const std::shared_ptr<Plot> plot = roses;
  check(plot->additional_output() == "Watering Limit, 10" &&
            printed(*plot) ==
                "[Gina's roses, Watering Limit, 10, 15, 20, {[Gina, 0]}, 1]",
        "additional_output gives exactly \"Watering Limit, n\"");
  check(plot->water(4) == 11 && plot->additional_output() == "Watering Limit, 6",
        "Watering via a Plot pointer reduces the limit, returns the reserve");
  bool unchanged = true;
  for (int amount : {7, 0, -1, INT_MIN, INT_MAX}) {
    unchanged = throws_runtime([&] { plot->water(amount); }) &&
                plot->get_reserve() == 11 &&
                plot->additional_output() == "Watering Limit, 6" && unchanged;
  }
  check(unchanged,
        "Amounts above the limit or nonpositive throw without any change");
  check(plot->refill(9) == 20 &&
            plot->additional_output() == "Watering Limit, 6",
        "refill works as before and does not raise the limit");
  check(plot->water(6) == 14 &&
            plot->additional_output() == "Watering Limit, 0" &&
            throws_runtime([&] { plot->water(1); }) &&
            plot->get_reserve() == 14,
        "The limit can be used up exactly; then watering throws");
  auto thirsty =
      std::make_shared<Watering_Limit_Plot>("Thirsty", 10, 2, gina, 100);
  check(throws_runtime([&] { thirsty->water(3); }) &&
            thirsty->get_reserve() == 2 &&
            thirsty->additional_output() == "Watering Limit, 100",
        "A failed parent watering changes neither reserve nor limit "
        "(limit > capacity is allowed)");
  check(thirsty->water(2) == 0 &&
            thirsty->additional_output() == "Watering Limit, 98" &&
            roses->additional_output() == "Watering Limit, 0",
        "Each object has its own limit");
  check(throws_runtime([&] {
          std::make_shared<Watering_Limit_Plot>("Bad", 10, 5, gina, 0);
        }) && throws_runtime([&] {
          std::make_shared<Watering_Limit_Plot>("Bad", 10, 5, gina, -1);
        }) && throws_runtime([&] {
          std::make_shared<Watering_Limit_Plot>("Bad", 10, 5, gina, INT_MIN);
        }),
        "Nonpositive limits are rejected");
  check(throws_runtime([&] {
          std::make_shared<Watering_Limit_Plot>("", 10, 5, gina, 1);
        }) && throws_runtime([&] {
          std::make_shared<Watering_Limit_Plot>("Bad", 0, 0, gina, 1);
        }) && throws_runtime([&] {
          std::make_shared<Watering_Limit_Plot>("Bad", 10, 11, gina, 1);
        }) && throws_runtime([&] {
          std::make_shared<Watering_Limit_Plot>("Bad", 10, 5, nullptr, 1);
        }),
        "The base-class conditions still apply");
  auto big = std::make_shared<Watering_Limit_Plot>("Big", 5, 5, gina, INT_MAX);
  check(big->water(5) == 0 &&
            big->additional_output() ==
                "Watering Limit, " + std::to_string(INT_MAX - 5),
        "A huge limit works without overflow");
  auto hugo = std::make_shared<Gardener>("Hugo");
  check(roses->share_plot(hugo) &&
            hugo->get_plots().at(roses->get_id()) == plot &&
            hugo->total_water() == 14,
        "A watering-limit plot can be shared like any other plot");
}

void task4_tests() {
  auto gus = std::make_shared<Gardener>("Gus");
  auto tank = std::make_shared<Open_Plot>("Tank", 50, 10, gus);
  auto glass = std::make_shared<Greenhouse_Plot>("Glass", 30, 12, gus, 5);
  auto limited = std::make_shared<Watering_Limit_Plot>("Limited", 30, 20, gus, 1);
  auto dry = std::make_shared<Open_Plot>("Dry", 30, 3, gus);
  const Water_Collector collector(
      {glass, limited, tank, expired_plot(), dry, glass}, tank, 10);
  check(collector.collect() == 2 && glass->get_reserve() == 2 &&
            limited->get_reserve() == 10 && dry->get_reserve() == 3 &&
            tank->get_reserve() == 30,
        "Moves exactly 10 from each possible distinct source; the target, "
        "expired and short sources are skipped");
  check(glass->additional_output() == "Greenhouse, 5" &&
            limited->additional_output() == "Watering Limit, 1",
        "Plot::water bypasses greenhouse overhead and the watering limit");
  check(collector.collect() == 1 && limited->get_reserve() == 0 &&
            tank->get_reserve() == 40,
        "Another call works with the current reserves");
  check(collector.collect() == 0 && glass->get_reserve() == 2 &&
            dry->get_reserve() == 3 && tank->get_reserve() == 40,
        "Nothing moves while no source has enough water");
  dry->refill(27);
  check(collector.collect() == 1 && dry->get_reserve() == 20 &&
            tank->get_reserve() == 50,
        "A transfer may fill the target exactly");
  check(collector.collect() == 0 && dry->get_reserve() == 20 &&
            tank->get_reserve() == 50,
        "A full target accepts nothing; sources keep their water");

  auto rich = std::make_shared<Open_Plot>("Rich", 100, 100, gus);
  auto sink = std::make_shared<Greenhouse_Plot>("Sink", 100, 0, gus, 7);
  const Water_Collector repeated({rich, rich, rich}, sink, 10);
  check(repeated.collect() == 1 && rich->get_reserve() == 90 &&
            sink->get_reserve() == 10 && repeated.collect() == 1 &&
            rich->get_reserve() == 80 && sink->get_reserve() == 20,
        "A repeated source counts once per call; a greenhouse target is "
        "refilled without overhead");

  const Water_Collector no_target({rich}, nullptr, 5);
  auto temporary = std::make_shared<Open_Plot>("Temporary", 50, 0, gus);
  const Water_Collector lost_target({rich}, temporary, 5);
  temporary.reset();
  const Water_Collector greedy({rich}, sink, INT_MAX);
  check(no_target.collect() == 0 && lost_target.collect() == 0 &&
            greedy.collect() == 0 && rich->get_reserve() == 80 &&
            sink->get_reserve() == 20,
        "A null or expired target and a huge amount give 0 without changes");
  check(throws_runtime([&] { const Water_Collector bad({rich}, sink, 0); }) &&
            throws_runtime([&] { const Water_Collector bad({rich}, sink, -1); }) &&
            throws_runtime(
                [&] { const Water_Collector bad({rich}, sink, INT_MIN); }),
        "Nonpositive amounts are rejected");

  std::weak_ptr<Plot> weak_source;
  std::weak_ptr<Plot> weak_target;
  std::unique_ptr<Water_Collector> kept;
  {
    auto source = std::make_shared<Open_Plot>("Source", 10, 10, gus);
    auto target = std::make_shared<Open_Plot>("Target", 10, 0, gus);
    weak_source = source;
    weak_target = target;
    kept = std::make_unique<Water_Collector>(
        std::vector<std::weak_ptr<Plot>>{source}, target, 1);
    check(kept->collect() == 1 && source->get_reserve() == 9 &&
              target->get_reserve() == 1,
          "A collector stored on the heap works");
  }
  check(weak_source.expired() && weak_target.expired() &&
            kept->collect() == 0,
        "The collector keeps neither sources nor target alive");
}
}  // namespace

int main() {
  std::cout << "Community Garden - extra task tests\n";
  section("Aufgabe 1: task1", task1_tests);
  section("Aufgabe 2: Association::swap_gardens", task2_tests);
  section("Aufgabe 3: Watering_Limit_Plot", task3_tests);
  section("Aufgabe 4: Water_Collector", task4_tests);
  std::cout << "\nResults: " << passed << " passed, " << failed
            << " failed.\n";
  return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
