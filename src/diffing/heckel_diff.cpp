/*
 * Copyright 2017 Rowun Giles - http://github.com/rowungiles
 * https://doi.org/10.1145/359460.359467
 */

/*
 * Passes 1 to 5 are the matching from Heckel's paper.
 * Pass 6 isn't in the paper. It matches leftover repeated items in order, inspired by IGListKit.
 * Pass 7 collects the results. Finding the fewest moves (find_items_in_order) isn't in the paper either.
 */

#include "../include/heckel_diff.hpp"
#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>
#include <limits>
#include <memory>
#include <functional>
#include <tuple>

namespace HeckelDiff {
    
    // Pass 1 & 2: Index the items being diffed
    template<typename T>
    void Algorithm<T>::index_item(const T &item,
                                  std::unordered_map<T, std::unique_ptr<Entry>> &symbol_table,
                                  std::function<void(Entry *&entry, const T &l_item)> &lambda) {

        auto &slot = symbol_table[item];

        if (!slot) {
            slot = std::make_unique<Entry>();
        }

        Entry *entry = slot.get();
        lambda(entry, item);
    }

    // Pass 1: Put new text into entry table
    template<typename T>
    void Algorithm<T>::pass1(const std::vector<T> &n,
                             std::unordered_map<T, std::unique_ptr<Entry>> &symbol_table,
                             std::vector<Record<T>> &na) {

        size_t i = 0;

        std::function<void(Entry *&entry, const T &item)> l = [&na, &i](Entry *&entry, const T &l_item) {

            entry->nc += 1;

            na[i] = Record<T>(l_item, entry);

            i += 1;
        };

        while (i < n.size()) {
            index_item(n[i], symbol_table, l);
        }
    }

    // Pass 2: Put old text into entry table
    template<typename T>
    void Algorithm<T>::pass2(const std::vector<T> &o,
                             std::unordered_map<T, std::unique_ptr<Entry>> &symbol_table,
                             std::vector<Record<T>> &oa) {

        size_t i = 0;

        std::function<void(Entry *&entry, const T &item)> l = [&oa, &i](Entry *&entry, const T &l_item) {

            entry->old_indexes.push_back(i);

            oa[i] = Record<T>(l_item, entry);

            i += 1;
        };

        while (i < o.size()) {
            index_item(o[i], symbol_table, l);
        }
    }

    // Pass 3: Find unaltered items
    /*
     * Observation 1
     * If a line occurs only once in each file, then it must be the same line, although it may have been moved.
     * We use this observation to locate unaltered lines that we subsequently exclude from further treatment.
     */
    template<typename T>
    void Algorithm<T>::pass3(std::vector<Record<T>> &na, std::vector<Record<T>> &oa) {

        size_t new_index = 0;

        for (const auto &record : na) {

            auto &entry = record.entry;

            if (entry->nc == 1 && entry->old_indexes.size() == 1) {

                const auto old_index = entry->old_indexes.front();

                oa[old_index].set_index(new_index);
                na[new_index].set_index(old_index);
            }

            new_index += 1;
        }
    }

    // Match two items if they are equal and neither is already matched
    template<typename T>
    void Algorithm<T>::match_if_equal(const size_t new_index, const size_t old_index,
                                      std::vector<Record<T>> &na,
                                      std::vector<Record<T>> &oa) {

        if (na[new_index].type != Record<T>::SymbolTableEntry ||
            oa[old_index].type != Record<T>::SymbolTableEntry ||
            na[new_index].entry != oa[old_index].entry) {
            return;
        }

        na[new_index].set_index(old_index);
        oa[old_index].set_index(new_index);
    }

    template<typename T>
    void Algorithm<T>::find_unchanged_blocks(const Record<T> &record, const Direction &direction, const size_t &i,
                                      std::vector<Record<T>> &na,
                                      std::vector<Record<T>> &oa) {

        switch (record.type) {

            case Record<T>::LineNumber: {

                const auto &index = record.index();

                const auto new_index = i + direction;
                const auto old_index = index + direction;

                if (new_index >= na.size() || old_index >= oa.size()) {
                    return;
                }

                match_if_equal(new_index, old_index, na, oa);

                break;
            }

            case Record<T>::SymbolTableEntry:
            default:
                break;
        }
    }

    // Pass 4 & 5: Find blocks of unchanged lines.
    /*
     * Observation 2
     * If a line has been found to be unaltered, and the lines immediately adjacent to it in both files are identical,
     * then these lines must be the same line. This information can be used to find blocks of unchanged lines.
     *
     * The paper also treats the start and end of both files as matching lines, so blocks can spread inwards from them.
     * Rather than storing those imaginary lines, pass 4 begins with the first items and pass 5 with the last items.
     */

    // Pass 4: Find ascending connected blocks
    template<typename T>
    void Algorithm<T>::pass4(std::vector<Record<T>> &na, std::vector<Record<T>> &oa) {

        size_t i = 0;

        if (na.empty() || oa.empty()) {
            return;
        }

        match_if_equal(0, 0, na, oa);

        for (const auto &record : na) {

            find_unchanged_blocks(record, Ascending, i, na, oa);

            i += 1;
        }
    }

    //  Pass 5: Find descending connected blocks
    template<typename T>
    void Algorithm<T>::pass5(std::vector<Record<T>> &na, std::vector<Record<T>> &oa) {

        if (na.empty() || oa.empty()) {
            return;
        }

        match_if_equal(na.size() - 1, oa.size() - 1, na, oa);

        for (auto j = na.size()-1; j != 0; --j) {

            find_unchanged_blocks(na[j], Descending, j, na, oa);
        }
    }

    // Pass 6: Pair up any remaining repeated items, in order
    /*
     * Not part of Heckel's paper, inspired by IGListKit. Repeated items that aren't next to a
     * matched item are still unmatched at this point.
     * Equal items are interchangeable, so pair each one with the first equal old item that is still free.
     */
    template<typename T>
    void Algorithm<T>::pass6(std::vector<Record<T>> &na, std::vector<Record<T>> &oa) {

        for (size_t new_index = 0; new_index < na.size(); ++new_index) {

            if (na[new_index].index() != NotFound) {
                continue;
            }

            auto &entry = *na[new_index].entry;

            // skip old items that passes 3 to 5 have already matched
            while (entry.next_old < entry.old_indexes.size() &&
                   oa[entry.old_indexes[entry.next_old]].index() != NotFound) {
                entry.next_old += 1;
            }

            if (entry.next_old < entry.old_indexes.size()) {

                const auto old_index = entry.old_indexes[entry.next_old];

                na[new_index].set_index(old_index);
                oa[old_index].set_index(new_index);
            }
        }
    }

    // Find the largest set of matched items that are in the same order in both files.
    /*
     * Not part of Heckel's paper or IGListKit.
     * This is the longest increasing subsequence of the old indexes, read in new order. These items can stay where
     * they are, so every other matched item has moved. Items only shifted by inserts, deletes or other moves are not
     * counted as moves themselves.
     */
    template<typename T>
    std::vector<bool> Algorithm<T>::find_items_in_order(const std::vector<Record<T>> &na) {

        // tails[k] is the new index of the item ending the best subsequence of length k + 1 so far
        std::vector<size_t> tails;
        std::vector<size_t> previous(na.size(), NotFound);

        for (size_t i = 0; i < na.size(); ++i) {

            if (na[i].index() == NotFound) {
                continue;
            }

            const auto tail = std::lower_bound(tails.begin(), tails.end(), na[i].index(),
                                               [&na](const size_t new_index, const size_t old_index) {
                                                   return na[new_index].index() < old_index;
                                               });

            if (tail != tails.begin()) {
                previous[i] = *(tail - 1);
            }

            if (tail == tails.end()) {
                tails.push_back(i);
            } else {
                *tail = i;
            }
        }

        std::vector<bool> in_order(na.size(), false);

        for (auto i = tails.empty() ? NotFound : tails.back(); i != NotFound; i = previous[i]) {
            in_order[i] = true;
        }

        return in_order;
    }

    template<typename T>
    std::vector<T> Algorithm<T>::populate_deleted_items(const std::vector<Record<T>> &oa) {
        std::vector<T> deleted;
        for (const auto &record : oa) {
            if (record.index() == NotFound) {
                deleted.push_back(record.value);
            }
        }
        return deleted;
    }

    template<typename T>
    auto Algorithm<T>::populate_new_items(const std::vector<Record<T>> &na) {

        std::vector<T> inserted, moved, unchanged;

        const auto in_order = find_items_in_order(na);

        size_t i = 0;

        for (const auto &record : na) {

            if (record.index() == NotFound) {

                inserted.push_back(record.value);

            } else if (in_order[i]) {

                unchanged.push_back(record.value);

            } else {

                moved.push_back(record.value);
            }

            i += 1;
        }

        return std::make_tuple(inserted, moved, unchanged);
    }

    // Pass 7: Collect the results
    template<typename T>
    const std::unordered_map<std::string, std::vector<T>> Algorithm<T>::pass7(std::vector<Record<T>> &na,
                                                                        std::vector<Record<T>> &oa) {

        const auto updates = populate_new_items(na);
        const auto deleted = populate_deleted_items(oa);

        const std::unordered_map<std::string, std::vector<T>> results {
                {INSERTED,  std::get<0>(updates)},
                {MOVED,     std::get<1>(updates)},
                {UNCHANGED, std::get<2>(updates)},
                {DELETED,   deleted}
        };

        return results;
    }

    // Pass 7, for diff_indexes: Collect the results as positions
    template<typename T>
    IndexDiff Algorithm<T>::collect_indexes(const std::vector<Record<T>> &na, const std::vector<Record<T>> &oa) {

        IndexDiff result;

        const auto in_order = find_items_in_order(na);

        for (size_t i = 0; i < oa.size(); ++i) {
            if (oa[i].index() == NotFound) {
                result.deleted.push_back(i);
            }
        }

        for (size_t i = 0; i < na.size(); ++i) {
            if (na[i].index() == NotFound) {
                result.inserted.push_back(i);
            } else if (!in_order[i]) {
                result.moved.push_back(Move {na[i].index(), i});
            }
        }

        return result;
    }

    template class Algorithm<std::string>;
    template struct Record<std::string>;

    template class Algorithm<size_t>;
    template struct Record<size_t>;

    template class Algorithm<uint32_t>;
    template struct Record<uint32_t>;

}  // namespace HeckelDiff
