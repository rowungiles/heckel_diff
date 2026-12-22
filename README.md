# heckel-diff

<img src="images/demo.gif" width="640" alt="Lettered tiles being inserted, deleted and moved as one list changes into another">

Project for learning C++. Inspired by IGListKit (https://github.com/Instagram/IGListKit).

Based on Paul Heckel's linear time diffing paper: "A technique for isolating differences between files", Communications of the ACM 21(4), 1978 (https://doi.org/10.1145/359460.359467)

Feedback gratefully received.

## Modify
The `Algorithm<T>` currently accepts `std::string`, `size_t` and `uint32_t`
- `vi example/main.cpp` (or favourite editor) and do your modifications
- `cmake -H. -Bbuild && cd build && make`

## Usage
- `diff(original, updated)` gives you the inserted, deleted, moved and unchanged items
- `diff_indexes(original, updated)` gives you the positions of the inserted, deleted and moved items. Unchanged items are left out as there's nothing to do for them

Deletes are positions in the original list, inserts are positions in the updated list, and moves have both (`from` and `to`).

To apply the positions: remove deletes and moves from the highest down, then add inserts and moves from the lowest up.

## Differences from the paper
The paper doesn't match repeated items unless they're next to something that already matched. I match whatever is left over in order, as IGListKit does.

The paper also finds blocks that swapped places but doesn't say which one moved. I use the longest increasing subsequence to pick, so as few items as possible are moved.

### Notes
`TEST(HeckelDiff, Benchmark)` checks that diffing 16,000 items takes no more than 16.67ms (60fps). You may have to adjust this for your computer. On an M3 Pro I can get to around 160,000 unique items using Release.

Sorting 2,000 rows takes about 0.6ms on an M3 Pro, compared to 388ms for Swift's `difference(from:)` and 43ms for `NSArray`'s. If you replace fewer than about 20 of those rows, Apple's are faster (about 140 for `NSArray`'s).

I use some of the non NSIndexPath test conditions from IGListKit (https://github.com/Instagram/IGListKit).

CPPLint.cfg is available.
