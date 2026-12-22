/*
 * Copyright 2017 Rowun Giles - http://github.com/rowungiles
 */

#ifndef HeckelDiff_H
#define HeckelDiff_H

#include <string>
#include <unordered_map>
#include <vector>
#include <limits>
#include <memory>
#include <functional>

namespace HeckelDiff {

    static const std::string INSERTED = "inserted";
    static const std::string DELETED = "deleted";
    static const std::string MOVED = "moved";
    static const std::string UNCHANGED = "unchanged";

    static const size_t NotFound = std::numeric_limits<size_t>::max();

    struct Move final {
        size_t from;  // position in the original list
        size_t to;    // position in the updated list
    };

    /*
     * To apply to the original list: remove the deleted and moved items, highest position first,
     * then add the inserted and moved items at their new positions, lowest position first.
     */
    struct IndexDiff final {
        std::vector<size_t> deleted;   // positions in the original list, ascending
        std::vector<size_t> inserted;  // positions in the updated list, ascending
        std::vector<Move> moved;       // ascending by new position
    };

    struct Entry final {

        // where the item occurs in the old file, in ascending order
        std::vector<size_t> old_indexes;

        // position in old_indexes of the next occurrence pass 6 should try
        size_t next_old = 0;

        // number of times the item occurs in the new file
        size_t nc = 0;
    };

    template<typename T>
    struct Record final {

    private:
        size_t m_index = NotFound;

    public:
        enum Type {
            SymbolTableEntry,
            LineNumber
        };

        T value {};
        Entry *entry = nullptr;
        Type type = SymbolTableEntry;


        Record<T>() {}

        Record<T>(const T value, Entry *entry) : value(value), entry(entry) {
            type = SymbolTableEntry;
        }

        void set_index(const size_t index) {
            m_index = index;
            type = LineNumber;
        }

        auto index() const {
            return m_index;
        }

        bool operator==(const Record<T> &rhs) const {
            return this->type == rhs.type && this->entry == rhs.entry;
        }

        bool operator!=(const Record<T> &rhs) const {
            return this->type != rhs.type || this->entry != rhs.entry;
        }
    };

    template<typename T>
    class Algorithm {

        enum Direction {
            Ascending = 1,
            Descending = - 1
        };

        std::unordered_map<T, std::unique_ptr<Entry>> symbol_table;
        std::vector<Record<T>> oa;
        std::vector<Record<T>> na;

        static void index_item(const T &item, std::unordered_map<T, std::unique_ptr<Entry>> &symbol_table, std::function<void(Entry *&entry, const T &l_item)> &lambda);
        static void match_if_equal(const size_t new_index, const size_t old_index, std::vector<Record<T>> &na, std::vector<Record<T>> &oa);
        static void find_unchanged_blocks(const Record<T> &record, const Direction &direction, const size_t &i, std::vector<Record<T>> &na, std::vector<Record<T>> &oa);
        static std::vector<T> populate_deleted_items(const std::vector<Record<T>> &oa);
        static std::vector<bool> find_items_in_order(const std::vector<Record<T>> &na);
        static auto populate_new_items(const std::vector<Record<T>> &na);

        static void pass1(const std::vector<T> &n, std::unordered_map<T, std::unique_ptr<Entry>> &symbolTable, std::vector<Record<T>> &na);

        static void pass2(const std::vector<T> &o, std::unordered_map<T, std::unique_ptr<Entry>>&symbolTable, std::vector<Record<T>> &oa);

        static void pass3(std::vector<Record<T>> &na, std::vector<Record<T>> &oa);

        static void pass4(std::vector<Record<T>> &na, std::vector<Record<T>> &oa);

        static void pass5(std::vector<Record<T>> &na, std::vector<Record<T>> &oa);

        static void pass6(std::vector<Record<T>> &na, std::vector<Record<T>> &oa);

        static const std::unordered_map<std::string, std::vector<T>> pass7(std::vector<Record<T>> &na, std::vector<Record<T>> &oa);

        static IndexDiff collect_indexes(const std::vector<Record<T>> &na, const std::vector<Record<T>> &oa);

        void match(const std::vector<T> &original, const std::vector<T> &updated) {

            oa.resize(original.size());
            na.resize(updated.size());

            pass1(updated, symbol_table, na);
            pass2(original, symbol_table, oa);
            pass3(na, oa);
            pass4(na, oa);
            pass5(na, oa);
            pass6(na, oa);
        }

        void clear() {

            symbol_table.clear();
            oa.clear();
            na.clear();
        }

    public:
        // The items that were inserted, deleted, moved and unchanged
        auto diff(const std::vector<T> &original, const std::vector<T> &updated) {

            match(original, updated);

            auto result = pass7(na, oa);

            clear();

            return result;
        }

        // The same diff as positions instead of items, for applying to a list or UI
        IndexDiff diff_indexes(const std::vector<T> &original, const std::vector<T> &updated) {

            match(original, updated);

            auto result = collect_indexes(na, oa);

            clear();

            return result;
        }
    };
}

#endif  // HeckelDiff_H
