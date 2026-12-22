/*
 * Copyright 2017 Rowun Giles - http://github.com/rowungiles
 */

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <random>
#include "gtest/gtest.h"
#include "heckel_diff.hpp"
#include "helpers.hpp"

template <typename T>
void checkExpectedType(const std::vector<T> *result, const std::vector<T> &actual) {

    if (result == nullptr) {
        return;
    }

    auto expected = *result;

    ASSERT_EQ(expected.size(), actual.size());

    for (size_t i = 0; i < actual.size(); ++i) {
        EXPECT_EQ(expected[i], actual[i]);
    }
}

/*
 * TODO: rather than points, optionals better represent the intent of expected.
 * Boost 1.63 was failing on macOS Sierra - try again when 1.64 is out.
 */

template <typename T>
void testExpectations(const std::vector<T> &original, const std::vector<T> &updated,
                      std::vector<T> *expected_inserted,
                      std::vector<T> *expected_deleted,
                      std::vector<T> *expected_moved,
                      std::vector<T> *expected_unchanged,
                      bool is_timed = false,
                      double not_greater_than_ms_time = 0.0) {

    HeckelDiff::Algorithm<T> h;

    std::unordered_map<std::string, std::vector<T>> actual;

    if (is_timed) {

        uint32_t samples = 10;

        auto sum_cputime_ms = 0.0;
        auto sum_wallclock_ms = 0.0;

        for (uint32_t i=0; i < samples; i+=1) {

            std::clock_t c_start = std::clock();
            auto t_start = std::chrono::steady_clock::now();

            actual = h.diff(original, updated);

            auto t_end = std::chrono::steady_clock::now();
            std::clock_t c_end = std::clock();

            sum_cputime_ms += 1000.0 * (c_end - c_start) / CLOCKS_PER_SEC;
            sum_wallclock_ms += std::chrono::duration<double, std::milli>(t_end - t_start).count();
        }

        std::cout << "\n"
                  << "Not greater than: "
                  << not_greater_than_ms_time
                  << " ms\n"
                  << std::fixed << std::setprecision(2) << "CPU time used: "
                  << (sum_cputime_ms / samples)
                  << " ms\n"
                  << "Wall clock time passed: "
                  << (sum_wallclock_ms / samples)
                  << " ms\n";

        EXPECT_GE(not_greater_than_ms_time, (sum_wallclock_ms / samples));

    } else {

        actual = h.diff(original, updated);
    }

    auto actual_inserted = actual[HeckelDiff::INSERTED];
    auto actual_deleted = actual[HeckelDiff::DELETED];
    auto actual_moved = actual[HeckelDiff::MOVED];
    auto actual_unchanged = actual[HeckelDiff::UNCHANGED];

    checkExpectedType<T>(expected_inserted, actual_inserted);
    checkExpectedType<T>(expected_deleted, actual_deleted);
    checkExpectedType<T>(expected_moved, actual_moved);
    checkExpectedType<T>(expected_unchanged, actual_unchanged);
}

TEST(HeckelDiff, CharactersInserted) {

    std::vector<std::string> original {"A", "X", "C", "Y", "D", "W", "E", "A", "E"};
    std::vector<std::string> updated {"A", "B", "C", "D", "E"};

    auto expected_inserted = new std::vector<std::string> {"B"};

    testExpectations<std::string>(original, updated, expected_inserted, nullptr, nullptr, nullptr);

    delete expected_inserted;
}

TEST(HeckelDiff, CharactersDeleted) {

    std::vector<std::string> original {"A", "X", "C", "Y", "D", "W", "E", "A", "E"};
    std::vector<std::string> updated {"A", "B", "C", "D", "E"};

    auto expected_deleted = new std::vector<std::string> {"X", "Y", "W", "E", "A"};

    testExpectations<std::string>(original, updated, nullptr, expected_deleted, nullptr, nullptr);

    delete expected_deleted;
}

TEST(HeckelDiff, CharactersMoved) {

    std::vector<std::string> original {"A", "X", "C", "Y", "D", "W", "E", "A", "E"};
    std::vector<std::string> updated {"A", "B", "C", "D", "E"};

    // "D" and "E" are only shifted by inserts and deletes, so nothing has moved
    auto expected_moved = new std::vector<std::string> {};

    testExpectations<std::string>(original, updated, nullptr, nullptr, expected_moved, nullptr);

    delete expected_moved;
}

TEST(HeckelDiff, CharactersUnchanged) {

    std::vector<std::string> original {"A", "X", "C", "Y", "D", "W", "E", "A", "E"};
    std::vector<std::string> updated {"A", "B", "C", "D", "E"};

    auto expected_unchanged = new std::vector<std::string> {"A", "C", "D", "E"};

    testExpectations<std::string>(original, updated, nullptr, nullptr, nullptr, expected_unchanged);

    delete expected_unchanged;
}

TEST(HeckelDiff, NoChange) {

    std::vector<std::string> original {"A", "X", "C", "Y", "D", "W", "E", "A", "E"};
    std::vector<std::string> updated {"A", "X", "C", "Y", "D", "W", "E", "A", "E"};

    auto expected_unchanged = new std::vector<std::string> {"A", "X", "C", "Y", "D", "W", "E", "A", "E"};

    testExpectations<std::string>(original, updated, nullptr, nullptr, nullptr, expected_unchanged);

    delete expected_unchanged;
}

TEST(HeckelDiff, CompleteChangeUpdate) {

    std::vector<std::string> original {};
    std::vector<std::string> updated {"A", "X", "C", "Y", "D", "W", "E", "A", "E"};

    auto expected_inserted = new std::vector<std::string> {"A", "X", "C", "Y", "D", "W", "E", "A", "E"};

    testExpectations<std::string>(original, updated, expected_inserted, nullptr, nullptr, nullptr);

    delete expected_inserted;
}

TEST(HeckelDiff, CompleteChangeOriginal) {

    std::vector<std::string> original {"A", "X", "C", "Y", "D", "W", "E", "A", "E"};
    std::vector<std::string> updated {};

    auto expected_deleted = new std::vector<std::string> {"A", "X", "C", "Y", "D", "W", "E", "A", "E"};

    testExpectations<std::string>(original, updated, nullptr, expected_deleted, nullptr, nullptr);

    delete expected_deleted;
}

TEST(HeckelDiff, BlockMove) {

    std::vector<std::string> original{"A", "B", "C", "D", "E", "F", "G", "H"};
    std::vector<std::string> updated{"E", "F", "G", "H", "A", "B", "C", "D"};

    auto expected_moved = new std::vector<std::string>{"E", "F", "G", "H"};

    testExpectations<std::string>(original, updated, nullptr, nullptr, expected_moved, nullptr);

    delete expected_moved;
}

TEST(HeckelDiff, Benchmark) {

    std::vector<size_t> original{};

    for (size_t i = 0; i < 16000; i+=1) {
        original.push_back(i);
    }

    std::vector<size_t> updated = original;

    std::reverse(original.begin(), original.end());

    auto one_frame = 16.67;  // 60fps
    testExpectations<size_t>(original, updated, nullptr, nullptr, nullptr, nullptr, true, one_frame);
}

//  MARK: Mixture of Scenarios
TEST(HeckelDiff, MixtureOfAllScenariosAndVariableLength) {

    std::vector<std::string> original {"A", "X", "C", "Y", "D", "W", "E", "A", "E"};
    std::vector<std::string> updated {"A", "B", "C", "D", "E", "A", "Y", "Y"};

    auto expected_deleted = new std::vector<std::string> {"X", "W", "E"};
    auto expected_inserted = new std::vector<std::string> {"B", "Y"};
    auto expected_moved = new std::vector<std::string> {"Y"};
    auto expected_unchanged = new std::vector<std::string> {"A", "C", "D", "E", "A"};

    testExpectations<std::string>(original, updated, expected_inserted,
                                  expected_deleted,
                                  expected_moved,
                                  expected_unchanged);

    delete expected_deleted;
    delete expected_inserted;
    delete expected_moved;
    delete expected_unchanged;
}

static std::vector<std::string> delimited_reference_manual_o() {
    const std::string reference_manual_o = "much writing is like snow , a mass of long words and phrases falls upon "
            "the relevant facts covering up the details .";
    return HeckelDiffHelpers::components_seperated_by_delimiter(reference_manual_o, ' ');
}

static std::vector<std::string> delimited_reference_manual_n() {
    const std::string reference_manual_n = "a mass of latin words falls upon the relevant facts like soft snow , "
            "covering up the details .";
    return HeckelDiffHelpers::components_seperated_by_delimiter(reference_manual_n, ' ');
}

// MARK: Testing the reference manual - https://doi.org/10.1145/359460.359467
TEST(HeckelDiff, ReferenceManualInserted) {

    std::vector<std::string> original = delimited_reference_manual_o();
    std::vector<std::string> updated = delimited_reference_manual_n();

    auto expected_inserted = new std::vector<std::string> {"latin", "soft"};

    testExpectations<std::string>(original, updated, expected_inserted, nullptr, nullptr, nullptr);

    delete expected_inserted;
}

TEST(HeckelDiff, ReferenceManualDeleted) {

    std::vector<std::string> original = delimited_reference_manual_o();
    std::vector<std::string> updated = delimited_reference_manual_n();

    auto expected_deleted = new std::vector<std::string> {"much", "writing", "is", "long", "and", "phrases"};

    testExpectations<std::string>(original, updated, nullptr, expected_deleted, nullptr, nullptr);

    delete expected_deleted;
}

TEST(HeckelDiff, ReferenceManualMoved) {

    std::vector<std::string> original = delimited_reference_manual_o();
    std::vector<std::string> updated = delimited_reference_manual_n();

    auto expected_moved = new std::vector<std::string> {"like", "snow", ","};

    testExpectations<std::string>(original, updated, nullptr, nullptr, expected_moved, nullptr);

    delete expected_moved;
}

TEST(HeckelDiff, ReferenceManualUnchanged) {

    std::vector<std::string> original = delimited_reference_manual_o();
    std::vector<std::string> updated = delimited_reference_manual_n();

    auto expected_unchanged = new std::vector<std::string> {"a", "mass", "of", "words", "falls", "upon", "the",
                                                            "relevant", "facts", "covering", "up", "the",
                                                            "details", "."};

    testExpectations<std::string>(original, updated, nullptr, nullptr, nullptr, expected_unchanged);

    delete expected_unchanged;
}

// The paper's block move example (page 265), where DEFG and AC swap places
TEST(HeckelDiff, ReferenceManualBlockMove) {

    std::vector<std::string> original {"A", "B", "C", "D", "E", "G"};
    std::vector<std::string> updated {"D", "E", "F", "G", "A", "C"};

    std::vector<std::string> expected_inserted {"F"};
    std::vector<std::string> expected_deleted {"B"};
    std::vector<std::string> expected_moved {"A", "C"};
    std::vector<std::string> expected_unchanged {"D", "E", "G"};

    testExpectations<std::string>(original, updated, &expected_inserted, &expected_deleted,
                                  &expected_moved, &expected_unchanged);
}

// Utilise several tests from IGListKit (https://github.com/Instagram/IGListKit) for more completeness.
TEST(HeckelDiff, IGListKitWhenDiffingEmptyArraysThatResultHasNoChanges) {

    std::vector<size_t> original {};
    std::vector<size_t> updated {};

    auto expected = new std::vector<size_t> {};

    testExpectations<size_t>(original, updated, expected, expected, expected, expected);

    delete expected;
}

TEST(HeckelDiff, IGListKitWhenDiffingFromEmptyArrayThatResultHasChanges) {

    std::vector<size_t> original {};
    std::vector<size_t> updated {1};

    auto expected = new std::vector<size_t> {1};

    testExpectations<size_t>(original, updated, expected, nullptr, nullptr, nullptr);

    delete expected;
}

TEST(HeckelDiff, IGListKitWhenSwappingObjectsThatResultHasMoves) {

    std::vector<size_t> original {1, 2};
    std::vector<size_t> updated {2, 1};

    auto expected = new std::vector<size_t> {2};

    testExpectations<size_t>(original, updated, nullptr, nullptr, expected, nullptr);

    delete expected;
}

TEST(HeckelDiff, IGListKitWhenMovingObjectsTogetherThatResultHasMoves) {

    std::vector<size_t> original {1, 2, 3, 3, 4};
    std::vector<size_t> updated {2, 3, 1, 3, 4};

    auto expected = new std::vector<size_t> {1};

    testExpectations<size_t>(original, updated, nullptr, nullptr, expected, nullptr);

    delete expected;
}

TEST(HeckelDiff, IGListKitWhenDeletingItemsWithInsertsWithMovesThatResultHasInsertsMovesAndDeletes) {

    std::vector<size_t> original {0, 1, 2, 3, 4, 5, 6, 7, 8};
    std::vector<size_t> updated  {0, 2, 3, 4, 7, 6, 9, 5, 10};

    auto expected_inserted = new std::vector<size_t> {9, 10};
    auto expected_deleted = new std::vector<size_t> {1, 8};
    auto expected_moved = new std::vector<size_t> {7, 6};

    testExpectations<size_t>(original, updated, expected_inserted, expected_deleted, expected_moved, nullptr);

    delete expected_inserted;
    delete expected_deleted;
    delete expected_moved;
}

TEST(HeckelDiff, IGListKitWhenInsertingObjectsWithArrayOfEqualObjectsThatChangeCountMatches) {

    std::vector<std::string> original {"dog", "dog"};
    std::vector<std::string> updated  {"dog", "dog", "dog", "dog"};

    auto expected = new std::vector<std::string> {"dog", "dog"};
    auto expected_moved = new std::vector<std::string> {};

    testExpectations<std::string>(original, updated, expected, nullptr, expected_moved, expected);

    delete expected;
    delete expected_moved;
}

TEST(HeckelDiff, IGListKitWhenDeletingObjectsWithArrayOfEqualObjectsThatChangeCountMatches) {

    std::vector<std::string> original {"dog", "dog", "dog", "dog"};
    std::vector<std::string> updated  {"dog", "dog"};

    auto expected = new std::vector<std::string> {"dog", "dog"};
    auto expected_moved = new std::vector<std::string> {};

    testExpectations<std::string>(original, updated, nullptr, expected, expected_moved, expected);

    delete expected;
    delete expected_moved;
}

// MARK: Regressions found by fuzzing
TEST(HeckelDiff, MatchesItemsBeyondOriginalLength) {

    std::vector<size_t> original {3};
    std::vector<size_t> updated {0, 2, 3, 1, 1, 2};

    std::vector<size_t> expected_inserted {0, 2, 1, 1, 2};
    std::vector<size_t> expected_deleted {};
    std::vector<size_t> expected_moved {};
    std::vector<size_t> expected_unchanged {3};

    testExpectations<size_t>(original, updated, &expected_inserted, &expected_deleted,
                             &expected_moved, &expected_unchanged);
}
TEST(HeckelDiff, OldItemIsMatchedAtMostOnce) {

    std::vector<size_t> original {2, 0, 3};
    std::vector<size_t> updated {0, 2, 0};

    std::vector<size_t> expected_inserted {0};
    std::vector<size_t> expected_deleted {3};
    std::vector<size_t> expected_moved {};
    std::vector<size_t> expected_unchanged {2, 0};

    testExpectations<size_t>(original, updated, &expected_inserted, &expected_deleted,
                             &expected_moved, &expected_unchanged);
}

// Issue #1: lines after an insert in the middle were reported as inserted
TEST(HeckelDiff, SameEnd) {

    std::vector<std::string> original {"1", "4", "5", "8", "9"};
    std::vector<std::string> updated {"1", "4", "5", "6", "7", "8", "9"};

    std::vector<std::string> expected_inserted {"6", "7"};
    std::vector<std::string> expected_deleted {};

    testExpectations<std::string>(original, updated, &expected_inserted, &expected_deleted, nullptr, nullptr);
}

// MARK: Moves
TEST(HeckelDiff, InsertAtFrontMovesNothing) {

    std::vector<std::string> original {"A", "B", "C"};
    std::vector<std::string> updated {"X", "A", "B", "C"};

    std::vector<std::string> expected_inserted {"X"};
    std::vector<std::string> expected_deleted {};
    std::vector<std::string> expected_moved {};
    std::vector<std::string> expected_unchanged {"A", "B", "C"};

    testExpectations<std::string>(original, updated, &expected_inserted, &expected_deleted,
                                  &expected_moved, &expected_unchanged);
}

TEST(HeckelDiff, MovingOneItemReportsOneMove) {

    std::vector<std::string> original {"A", "B", "C"};
    std::vector<std::string> updated {"B", "C", "A"};

    std::vector<std::string> expected_inserted {};
    std::vector<std::string> expected_deleted {};
    std::vector<std::string> expected_moved {"A"};
    std::vector<std::string> expected_unchanged {"B", "C"};

    testExpectations<std::string>(original, updated, &expected_inserted, &expected_deleted,
                                  &expected_moved, &expected_unchanged);
}

// MARK: Repeated items
// Matching the first old "X" instead of the one next to "B" would report a move
TEST(HeckelDiff, RepeatedItemIsMatchedByFollowingItsNeighbour) {

    std::vector<std::string> original {"A", "X", "B", "X"};
    std::vector<std::string> updated {"B", "X"};

    std::vector<std::string> expected_inserted {};
    std::vector<std::string> expected_deleted {"A", "X"};
    std::vector<std::string> expected_moved {};
    std::vector<std::string> expected_unchanged {"B", "X"};

    testExpectations<std::string>(original, updated, &expected_inserted, &expected_deleted,
                                  &expected_moved, &expected_unchanged);
}

// As above, but the repeated item comes before its unique neighbour
TEST(HeckelDiff, RepeatedItemIsMatchedByPrecedingItsNeighbour) {

    std::vector<std::string> original {"X", "A", "X", "B"};
    std::vector<std::string> updated {"A", "C", "X", "B"};

    std::vector<std::string> expected_inserted {"C"};
    std::vector<std::string> expected_deleted {"X"};
    std::vector<std::string> expected_moved {};
    std::vector<std::string> expected_unchanged {"A", "X", "B"};

    testExpectations<std::string>(original, updated, &expected_inserted, &expected_deleted,
                                  &expected_moved, &expected_unchanged);
}

TEST(HeckelDiff, OnlyRepeatedItemsAreMatchedInOrder) {

    std::vector<std::string> original {"A", "B", "A", "B"};
    std::vector<std::string> updated {"A", "A", "B", "B", "B"};

    std::vector<std::string> expected_inserted {"B"};
    std::vector<std::string> expected_deleted {};
    std::vector<std::string> expected_moved {"A"};
    std::vector<std::string> expected_unchanged {"A", "B", "B"};

    testExpectations<std::string>(original, updated, &expected_inserted, &expected_deleted,
                                  &expected_moved, &expected_unchanged);
}

// MARK: Start and end of the lists count as matched
// Nothing is unique, so only the end of the lists shows that the last "B", "A" is the pair that was kept
TEST(HeckelDiff, RepeatedItemsAreMatchedInwardsFromTheEnd) {

    std::vector<std::string> original {"A", "A", "B", "B", "A"};
    std::vector<std::string> updated {"B", "A"};

    std::vector<std::string> expected_inserted {};
    std::vector<std::string> expected_deleted {"A", "A", "B"};
    std::vector<std::string> expected_moved {};
    std::vector<std::string> expected_unchanged {"B", "A"};

    testExpectations<std::string>(original, updated, &expected_inserted, &expected_deleted,
                                  &expected_moved, &expected_unchanged);
}

// The first "A" is kept because it starts both lists, so the "A" after "B" is the one deleted
TEST(HeckelDiff, RepeatedItemsAreMatchedInwardsFromTheStart) {

    std::vector<std::string> original {"A", "B", "A", "C"};
    std::vector<std::string> updated {"A", "C"};

    std::vector<std::string> expected_inserted {};
    std::vector<std::string> expected_deleted {"B", "A"};
    std::vector<std::string> expected_moved {};
    std::vector<std::string> expected_unchanged {"A", "C"};

    testExpectations<std::string>(original, updated, &expected_inserted, &expected_deleted,
                                  &expected_moved, &expected_unchanged);
}

// MARK: Positions
// Apply the diff to the original list, as described in heckel_diff.hpp
template <typename T>
std::vector<T> applyIndexDiff(const std::vector<T> &original, const std::vector<T> &updated,
                              const HeckelDiff::IndexDiff &changes) {

    std::vector<size_t> removals = changes.deleted;
    std::vector<std::pair<size_t, T>> additions;

    for (const auto &index : changes.inserted) {
        additions.push_back({index, updated.at(index)});
    }

    for (const auto &move : changes.moved) {
        removals.push_back(move.from);
        additions.push_back({move.to, original.at(move.from)});
    }

    std::sort(removals.rbegin(), removals.rend());
    std::sort(additions.begin(), additions.end());

    auto result = original;

    for (const auto &index : removals) {
        if (index >= result.size()) {
            ADD_FAILURE() << "can't remove position " << index;
            return result;
        }
        result.erase(result.begin() + index);
    }

    for (const auto &addition : additions) {
        if (addition.first > result.size()) {
            ADD_FAILURE() << "can't add at position " << addition.first;
            return result;
        }
        result.insert(result.begin() + addition.first, addition.second);
    }

    return result;
}

TEST(HeckelDiff, IndexesOfInsertAndMove) {

    std::vector<std::string> original {"A", "B", "C"};
    std::vector<std::string> updated {"X", "B", "C", "A"};

    HeckelDiff::Algorithm<std::string> h;
    const auto changes = h.diff_indexes(original, updated);

    EXPECT_EQ(changes.inserted, (std::vector<size_t> {0}));
    EXPECT_TRUE(changes.deleted.empty());
    ASSERT_EQ(changes.moved.size(), 1u);
    EXPECT_EQ(changes.moved[0].from, 0u);
    EXPECT_EQ(changes.moved[0].to, 3u);
    EXPECT_EQ(applyIndexDiff(original, updated, changes), updated);
}

TEST(HeckelDiff, IndexesOfDeletesUseOriginalPositions) {

    std::vector<std::string> original {"A", "X", "B", "X"};
    std::vector<std::string> updated {"B", "X"};

    HeckelDiff::Algorithm<std::string> h;
    const auto changes = h.diff_indexes(original, updated);

    EXPECT_EQ(changes.deleted, (std::vector<size_t> {0, 1}));
    EXPECT_TRUE(changes.inserted.empty());
    EXPECT_TRUE(changes.moved.empty());
    EXPECT_EQ(applyIndexDiff(original, updated, changes), updated);
}

TEST(HeckelDiff, IndexesWithEmptyLists) {

    const std::vector<size_t> empty {};
    const std::vector<size_t> items {7, 8};

    HeckelDiff::Algorithm<size_t> h;

    const auto none = h.diff_indexes(empty, empty);
    EXPECT_TRUE(none.deleted.empty() && none.inserted.empty() && none.moved.empty());

    EXPECT_EQ(h.diff_indexes(empty, items).inserted, (std::vector<size_t> {0, 1}));
    EXPECT_EQ(h.diff_indexes(items, empty).deleted, (std::vector<size_t> {0, 1}));
}

// Random lists, from all repeats to mostly unique. The seed is fixed so failures can be reproduced.
TEST(HeckelDiff, ApplyingIndexesProducesUpdatedList) {

    std::mt19937 random(1);
    HeckelDiff::Algorithm<size_t> h;

    for (size_t i = 0; i < 5000; ++i) {

        const auto distinct_items = 1 + random() % 30;

        std::vector<size_t> original(random() % 20);
        std::vector<size_t> updated(random() % 20);

        for (auto &item : original) { item = random() % distinct_items; }
        for (auto &item : updated) { item = random() % distinct_items; }

        const auto changes = h.diff_indexes(original, updated);

        ASSERT_EQ(applyIndexDiff(original, updated, changes), updated) << "random list " << i;

        // both methods must describe the same diff
        auto items = h.diff(original, updated);
        std::vector<size_t> deleted, inserted, moved;

        for (const auto &index : changes.deleted) { deleted.push_back(original[index]); }
        for (const auto &index : changes.inserted) { inserted.push_back(updated[index]); }
        for (const auto &move : changes.moved) { moved.push_back(updated[move.to]); }

        ASSERT_EQ(items[HeckelDiff::DELETED], deleted) << "random list " << i;
        ASSERT_EQ(items[HeckelDiff::INSERTED], inserted) << "random list " << i;
        ASSERT_EQ(items[HeckelDiff::MOVED], moved) << "random list " << i;
    }
}
