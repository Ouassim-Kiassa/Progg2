#include "association.h"
#include "garden.h"
#include "gardener.h"
#include "plot.h"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>

// Base assignment only. Build with:
// clang++ -std=c++17 -Wall -Wextra -Wpedantic main.cpp plot.cpp gardener.cpp garden.cpp association.cpp -o garden_tests
namespace {
int passed = 0;
int failed = 0;
constexpr unsigned missing = std::numeric_limits<unsigned>::max();
constexpr int huge = std::numeric_limits<int>::max();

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

// Check the required type constraints without constructing extra objects.
static_assert(std::is_abstract_v<Plot>);
static_assert(std::has_virtual_destructor_v<Plot>);
static_assert(std::is_base_of_v<std::enable_shared_from_this<Plot>, Plot>);
static_assert(std::is_base_of_v<std::enable_shared_from_this<Gardener>, Gardener>);
static_assert(!std::is_copy_constructible_v<Gardener> &&
              !std::is_move_constructible_v<Gardener> &&
              !std::is_copy_assignable_v<Gardener> &&
              !std::is_move_assignable_v<Gardener>);
static_assert(!std::is_copy_constructible_v<Open_Plot> &&
              !std::is_move_constructible_v<Open_Plot> &&
              !std::is_copy_assignable_v<Open_Plot> &&
              !std::is_move_assignable_v<Open_Plot>);
static_assert(!std::is_copy_constructible_v<Greenhouse_Plot> &&
              !std::is_move_constructible_v<Greenhouse_Plot> &&
              !std::is_copy_assignable_v<Greenhouse_Plot> &&
              !std::is_move_assignable_v<Greenhouse_Plot>);

void construction() {
  check(throws_runtime([] { Association bad(""); }) &&
        throws_runtime([] { Garden bad(""); }) &&
        throws_runtime([] { std::make_shared<Gardener>(""); }),
        "Empty association, garden and gardener names are rejected");
  auto lisa = std::make_shared<Gardener>("Lisa Simpson");
  check(lisa->get_id() == 0 && lisa->get_name() == "Lisa Simpson" &&
        lisa->get_plots().empty() && lisa->total_water() == 0,
        "Lisa starts with gardener ID 0 and no plots");

  struct InvalidPlot { std::string name; int capacity; int reserve; };
  const InvalidPlot invalid[] = {
      {"", 20, 10}, {"Bart's radishes", 0, 0},
      {"Bart's radishes", -1, 0}, {"Bart's radishes", 10001, 0},
      {"Bart's radishes", huge, 0}, {"Bart's radishes", 20, -1},
      {"Bart's radishes", 20, 21}, {"Bart's radishes", 20, huge}};
  bool rejected = true;
  for (const auto& args : invalid) {
    // Evaluate every case, even after a failure.
    const bool open = throws_runtime([&] {
      std::make_shared<Open_Plot>(args.name, args.capacity, args.reserve, lisa);
    });
    const bool greenhouse = throws_runtime([&] {
      std::make_shared<Greenhouse_Plot>(args.name, args.capacity, args.reserve, lisa, 1);
    });
    rejected = open && greenhouse && rejected;
  }
  check(rejected, "Both plot types reject invalid names, capacities and reserves");
  check(throws_runtime([] { std::make_shared<Open_Plot>("Bart's radishes", 20, 10, nullptr); }) &&
        throws_runtime([] { std::make_shared<Greenhouse_Plot>("Bart's radishes", 20, 10, nullptr, 1); }),
        "Both plot types require a non-null initial gardener");
  bool overheads = true;
  for (int overhead : {-1, 0, 21, huge}) {
    const bool result = throws_runtime([&] {
      lisa->create_plot("Lisa's tomatoes", 20, 10, Plot_Type::GREENHOUSE, overhead);
    });
    overheads = result && overheads;
  }
  check(overheads && lisa->get_plots().empty(),
        "Invalid greenhouse overheads leave Lisa's map empty");
  const auto first = lisa->create_plot("Lisa's herbs", 1, 0, Plot_Type::OPEN, huge);
  const auto second = lisa->create_plot("Lisa's tomatoes", 10000, 10000,
                                        Plot_Type::GREENHOUSE, 10000);
  check(first == 0 && second == 1,
        "Failed plots consume no IDs; both subtypes share one sequence");
  const auto herbs = lisa->get_plots().at(first);
  const auto tomatoes = lisa->get_plots().at(second);
  check(herbs->get_name() == "Lisa's herbs" && herbs->get_capacity() == 1 &&
        herbs->get_reserve() == 0 && herbs->gardener_count() == 1 &&
        tomatoes->get_capacity() == 10000 && tomatoes->get_reserve() == 10000,
        "Boundary capacities/reserves work; open plots ignore overhead");
  check(throws_runtime([&] { std::make_shared<Gardener>(""); }),
        "A later invalid gardener is also rejected");
  auto bart = std::make_shared<Gardener>("Bart Simpson");
  check(bart->get_id() == lisa->get_id() + 1,
        "Failed gardener construction consumes no ID");
  auto direct = std::make_shared<Open_Plot>("Bart's radishes", 10, 5, bart);
  check(direct->gardener_count() == 1 && bart->get_plots().empty(),
        "Direct plot construction records a weak gardener without registering itself");
  auto whitespace = std::make_shared<Gardener>(" ");
  check(whitespace->get_name() == " ", "A whitespace name is nonempty and valid");
}

void watering() {
  auto marge = std::make_shared<Gardener>("Marge Simpson");
  auto open_id = marge->create_plot("Marge's herbs", 20, 12);
  auto glass_id = marge->create_plot("Marge's tomatoes", 30, 18, Plot_Type::GREENHOUSE, 3);
  std::shared_ptr<Plot> open = marge->get_plots().at(open_id);
  std::shared_ptr<Plot> glass = marge->get_plots().at(glass_id);
  std::cout << "  Before the morning watering: " << *marge << '\n';
  check(open->water(4) == 8 && glass->water(4) == 11,
        "Morning watering uses 4 outdoors and 7 in the greenhouse via Plot pointers");
  check(open->refill(12) == 20 && glass->refill(19) == 30 && marge->total_water() == 50,
        "Evening refill reaches capacity without greenhouse overhead");
  bool unchanged = true;
  for (const auto& plot : {open, glass}) {
    const int before = plot->get_reserve();
    for (int amount : {0, -1, huge}) {
      const bool water = throws_runtime([&] { plot->water(amount); });
      const bool refill = throws_runtime([&] { plot->refill(amount); });
      unchanged = water && refill && plot->get_reserve() == before && unchanged;
    }
    const bool full = throws_runtime([&] { plot->refill(1); });
    unchanged = full && plot->get_reserve() == before && unchanged;
  }
  check(unchanged, "Zero, negative, huge and over-capacity operations reject without mutation");
  check(throws_runtime([&] { glass->water(28); }) && glass->get_reserve() == 30,
        "Greenhouse rejects watering when only the overhead would exceed reserve");
  check(open->water(20) == 0 && glass->water(27) == 0,
        "Exact consumption can empty either plot");
  check(throws_runtime([&] { open->water(1); }) &&
        throws_runtime([&] { glass->water(1); }) && marge->total_water() == 0,
        "Empty plots reject further watering");
  std::cout << "  After the dry afternoon: " << *marge << '\n';
}

void sharing_and_transfers() {
  auto homer = std::make_shared<Gardener>("Homer Simpson");
  auto ned = std::make_shared<Gardener>("Ned Flanders");
  auto hid = homer->create_plot("Homer's peppers", 40, 30);
  auto nid = ned->create_plot("Ned's tomatoes", 30, 10, Plot_Type::GREENHOUSE, 3);
  auto peppers = homer->get_plots().at(hid);
  auto tomatoes = ned->get_plots().at(nid);
  check(homer->share_plot(hid, ned) && ned->get_plots().at(hid) == peppers &&
        peppers->gardener_count() == 2 && ned->total_water() == 40,
        "Homer shares the same peppers with Ned; each counts their full reserve");
  check(!peppers->share_plot(ned) && !homer->share_plot(hid, homer) &&
        !peppers->share_plot(nullptr) && !homer->share_plot(missing, ned) &&
        peppers->gardener_count() == 2 && ned->get_plots().size() == 2,
        "Duplicate, self, null and missing-plot shares change nothing");
  check(homer->transfer_water(8, hid, ned, nid) && peppers->get_reserve() == 22 &&
        tomatoes->get_reserve() == 18 && homer->total_water() == 22 && ned->total_water() == 40,
        "Homer lends 8 water units to Ned; shared totals update immediately");
  check(ned->transfer_water(5, nid, homer, hid) && tomatoes->get_reserve() == 13 &&
        peppers->get_reserve() == 27,
        "A greenhouse source transfers exactly 5 without overhead");
  check(ned->transfer_water(2, hid, ned, nid) && peppers->get_reserve() == 25 &&
        tomatoes->get_reserve() == 15,
        "Ned can transfer between two different plots of his own");
  bool rejected = true;
  for (int amount : {0, -1, huge}) {
    // Huge positive amounts return false; nonpositive amounts must throw first.
    const bool result = amount == huge
        ? !homer->transfer_water(amount, hid, ned, nid)
        : throws_runtime([&] { homer->transfer_water(amount, missing, nullptr, nid); });
    rejected = result && rejected;
  }
  check(rejected && throws_runtime([&] { homer->transfer_water(1, missing, nullptr, missing); }) &&
        throws_runtime([&] { homer->transfer_water(1, hid, ned, hid); }),
        "Invalid amounts and identical IDs have the required rejection priority");
  check(!homer->transfer_water(1, hid, nullptr, nid) &&
        !homer->transfer_water(1, missing, ned, nid) &&
        !homer->transfer_water(1, hid, ned, missing) &&
        !homer->transfer_water(26, hid, ned, nid) &&
        !homer->transfer_water(16, hid, ned, nid) &&
        peppers->get_reserve() == 25 && tomatoes->get_reserve() == 15,
        "Missing endpoints, shortage and insufficient destination space preserve both reserves");
  check(homer->transfer_water(15, hid, ned, nid) && tomatoes->get_reserve() == 30 &&
        ned->transfer_water(30, nid, homer, hid) && tomatoes->get_reserve() == 0 &&
        peppers->get_reserve() == 40,
        "Transfers can exactly fill a destination and empty a greenhouse source");
  std::cout << "  After helping each other: " << *ned << '\n';
  check(peppers->remove_gardener(homer->get_id()) && homer->get_plots().empty() &&
        homer->total_water() == 0 && peppers->gardener_count() == 1,
        "Explicit removal detaches Homer on both sides");
  check(!peppers->remove_gardener(ned->get_id()) && !peppers->remove_gardener(missing) &&
        ned->get_plots().at(hid) == peppers && peppers->gardener_count() == 1,
        "The last live gardener stays attached; missing removal returns false");
  check(peppers->share_plot(homer) && homer->get_plots().at(hid) == peppers,
        "A removed gardener can rejoin through Plot::share_plot");
}

void associations() {
  Association springfield("Springfield Neighbours");
  Association shelbyville("Shelbyville Neighbours");
  Association burns("Mr. Burns' Club");
  check(throws_runtime([&] { springfield.get_gardeners(); }) &&
        throws_runtime([&] { springfield.create_gardener("Moe Szyslak", "Moe's mint", 10, 5); }) &&
        throws_runtime([&] { springfield.remove_gardener(missing); }),
        "All garden forwarding methods throw while the association is empty");
  check(!springfield.transfer_garden(shelbyville) &&
        throws_runtime([&] { springfield.create_garden(""); }) &&
        printed(springfield) == "[Springfield Neighbours]",
        "Empty transfer fails; an invalid garden leaves the association empty");
  check(springfield.create_garden("Springfield Community Garden") &&
        !springfield.create_garden("") && burns.create_garden("Burns' Estate"),
        "A first garden is created; an existing garden rejects even an invalid replacement");
  auto id = springfield.create_gardener("Moe Szyslak", "Moe's mint", 20, 12);
  auto moe = springfield.get_gardeners().at(id);
  auto mint = moe->get_plots().begin()->second;
  const auto* original_map = &springfield.get_gardeners();
  check(!springfield.transfer_garden(springfield) && !springfield.transfer_garden(burns),
        "Self-transfer and transfer to an occupied association fail");
  check(springfield.transfer_garden(shelbyville) &&
        &shelbyville.get_gardeners() == original_map &&
        shelbyville.get_gardeners().at(id) == moe &&
        moe->get_plots().at(mint->get_id()) == mint &&
        printed(springfield) == "[Springfield Neighbours]",
        "Moving a garden preserves the garden map, gardener and plot identities");
  check(throws_runtime([&] { springfield.get_gardeners(); }) &&
        throws_runtime([&] { springfield.remove_gardener(id); }) &&
        throws_runtime([&] { springfield.create_gardener("Barney Gumble", "Barney's hops", 10, 5); }),
        "The source association is empty after the move");
  std::cout << "  New owner: " << shelbyville << '\n';
  check(shelbyville.remove_gardener(id) && !shelbyville.remove_gardener(id) &&
        moe->get_plots().at(mint->get_id()) == mint && mint->gardener_count() == 1,
        "Association removal releases its reference but preserves externally retained Moe");

  Garden school("Springfield Elementary");
  check(throws_runtime([&] { school.create_gardener("", "Willie's cabbages", 20, 10); }) &&
        throws_runtime([&] { school.create_gardener("Groundskeeper Willie", "", 20, 10); }) &&
        throws_runtime([&] { school.create_gardener("Groundskeeper Willie", "Willie's cabbages", 20, 10, Plot_Type::GREENHOUSE, 0); }) &&
        school.get_gardeners().empty(),
        "Failed gardener or initial-plot construction never publishes a garden entry");
  auto willie = school.create_gardener("Groundskeeper Willie", "Willie's cabbages", 20, 10);
  auto retained = school.get_gardeners().at(willie);
  check(school.remove_gardener(willie) && !school.remove_gardener(willie) &&
        !school.remove_gardener(missing) && retained->total_water() == 10,
        "Direct Garden creation/removal also respects external ownership");
}

void lifetimes() {
  Garden garden("Evergreen Terrace");
  auto id = garden.create_gardener("Abraham Simpson", "Grandpa's onions", 20, 12);
  auto grandpa = garden.get_gardeners().at(id);
  auto onions = grandpa->get_plots().begin()->second;
  auto maggie = std::make_shared<Gardener>("Maggie Simpson");
  onions->share_plot(maggie);
  std::weak_ptr<Gardener> weak_grandpa = grandpa;
  std::weak_ptr<Gardener> weak_maggie = maggie;
  std::weak_ptr<Plot> weak_onions = onions;
  garden.remove_gardener(id);
  check(!weak_grandpa.expired() && onions->gardener_count() == 2,
        "Grandpa remains responsible while an external shared_ptr retains him");
  grandpa.reset();
  check(weak_grandpa.expired() && onions->gardener_count() == 1 &&
        maggie->get_plots().at(onions->get_id()) == onions,
        "Grandpa's destruction expires his weak entry; Maggie keeps the plot alive");
  check(!onions->remove_gardener(id) && !onions->remove_gardener(maggie->get_id()) &&
        onions->gardener_count() == 1,
        "Expired entries return false and do not permit removal of the last live gardener");
  maggie.reset();
  check(weak_maggie.expired() && onions->gardener_count() == 0 &&
        printed(*onions) == "[Grandpa's onions, Open, 12, 20, {}, 0]",
        "An external plot outlives every gardener and omits expired entries from output");
  std::cout << "  Retained plot: " << *onions << '\n';
  auto milhouse = std::make_shared<Gardener>("Milhouse Van Houten");
  check(onions->share_plot(milhouse) && milhouse->get_plots().at(onions->get_id()) == onions &&
        onions->gardener_count() == 1,
        "Milhouse can take responsibility for an orphaned plot");
  milhouse.reset();
  onions.reset();
  check(weak_onions.expired(), "The final external plot reference releases the orphaned plot");
  std::weak_ptr<Gardener> weak_bart;
  std::weak_ptr<Plot> weak_radishes;
  {
    auto bart = std::make_shared<Gardener>("Bart Simpson");
    const auto plot = bart->create_plot("Bart's radishes", 10, 5);
    weak_bart = bart;
    weak_radishes = bart->get_plots().at(plot);
  }
  check(weak_bart.expired() && weak_radishes.expired(),
        "Without external owners, gardener and plot both disappear: no strong cycle");
}

void formatting() {
  Association club("Springfield Neighbours");
  club.create_garden("Evergreen Terrace");
  auto mid = club.create_gardener("Marge Simpson", "Marge's herbs", 20, 12);
  auto nid = club.create_gardener("Ned Flanders", "Ned's tomatoes", 30, 18, Plot_Type::GREENHOUSE, 3);
  auto marge = club.get_gardeners().at(mid);
  auto ned = club.get_gardeners().at(nid);
  auto herbs = marge->get_plots().begin()->second;
  auto tomatoes = ned->get_plots().begin()->second;
  check(printed(Plot_Type::OPEN) == "Open" && printed(Plot_Type::GREENHOUSE) == "Greenhouse" &&
        herbs->additional_output() == "Open" && tomatoes->additional_output() == "Greenhouse, 3",
        "Plot types and virtual additional_output use the exact required text");
  check(printed(*herbs) == "[Marge's herbs, Open, 12, 20, {[Marge Simpson, 12]}, 1]" &&
        printed(*tomatoes) == "[Ned's tomatoes, Greenhouse, 3, 18, 30, {[Ned Flanders, 18]}, 1]",
        "Full plot output has exact fields, spaces and nonrecursive gardener summaries");
  check(printed(*marge) == "[Marge Simpson, {[Marge's herbs, 1]}, 12]" &&
        printed(*ned) == "[Ned Flanders, {[Ned's tomatoes, 1]}, 18]" &&
        printed(club) == "[Springfield Neighbours, [Evergreen Terrace, {[Marge Simpson, {[Marge's herbs, 1]}, 12], [Ned Flanders, {[Ned's tomatoes, 1]}, 18]}]]",
        "Gardener, garden and association output exactly matches the nested format");
  // Insert older objects after newer ones to distinguish key order from insertion order.
  auto bart = std::make_shared<Gardener>("Bart Simpson");
  herbs->share_plot(bart);
  herbs->share_plot(ned);
  tomatoes->share_plot(marge);
  check(printed(*herbs) == "[Marge's herbs, Open, 12, 20, {[Marge Simpson, 30], [Ned Flanders, 30], [Bart Simpson, 12]}, 3]" &&
        printed(*ned) == "[Ned Flanders, {[Marge's herbs, 3], [Ned's tomatoes, 2]}, 30]",
        "Entries follow ascending IDs rather than insertion order; shared totals are current");
  herbs->water(2);
  check(printed(*herbs) == "[Marge's herbs, Open, 10, 20, {[Marge Simpson, 28], [Ned Flanders, 28], [Bart Simpson, 10]}, 3]",
        "Formatted totals reflect watering immediately for every responsible gardener");
  Garden empty("Springfield Elementary");
  Association empty_club("Mr. Burns' Club");
  auto ralph = std::make_shared<Gardener>("Ralph Wiggum");
  check(printed(empty) == "[Springfield Elementary, {}]" &&
        printed(empty_club) == "[Mr. Burns' Club]" && printed(*ralph) == "[Ralph Wiggum, {}, 0]",
        "Empty containers and an association without a garden have exact output");
  auto unusual = std::make_shared<Gardener>("Krusty, [the Clown]");
  check(printed(*unusual) == "[Krusty, [the Clown], {}, 0]",
        "Names print verbatim, including punctuation");
  std::ostringstream out;
  bool same_stream = &(out << Plot_Type::OPEN) == &out;
  same_stream = &(out << *herbs) == &out && same_stream;
  same_stream = &(out << *marge) == &out && same_stream;
  same_stream = &(out << empty) == &out && same_stream;
  same_stream = &(out << club) == &out && same_stream;
  check(same_stream && out.str().find('\n') == std::string::npos,
        "Every stream operator returns the supplied stream and adds no newline");
  std::cout << "  Shared garden snapshot: " << club << '\n';
}
} // namespace

int main() {
  std::cout << "Springfield Community Garden - C++17 base assignment tests\n";
  section("1. Signing up: constructors, boundaries and IDs", construction);
  section("2. A day in Marge's garden: watering and refilling", watering);
  section("3. Good neighbours: sharing, transfers and detaching", sharing_and_transfers);
  section("4. Community administration: gardens and associations", associations);
  section("5. Moving away: ownership and weak references", lifetimes);
  section("6. The noticeboard: exact formatted output", formatting);
  std::cout << "\nResults: " << passed << " passed, " << failed << " failed.\n";
  return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}