#pragma once
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "pf/page_accessor.hpp"

namespace pf {

// B+tree, every node = one page, at most 4 keys per node. Leaves are linked.
// Delete is lazy (no borrowing or merging).
class BTreeIndex {
 public:
  static constexpr std::size_t kMaxKeys = 4;

  explicit BTreeIndex(PageAccessor& io) : io_(io) {
    nodes_.emplace_back();  // index 0 unused: page ids start at 1
    root_ = NewNode(true);  // empty root leaf on page 1 (creation not counted)
  }

  bool Get(Key k) {
    PageId leaf = Descend(k, nullptr, true);
    const auto& keys = N(leaf).keys;
    bool found = std::binary_search(keys.begin(), keys.end(), k);
    if (found) ++gets_found_;
    return found;
  }

  void Insert(Key k) {
    std::vector<PageId> path;
    PageId leaf = Descend(k, &path, false);
    io_.Write(leaf);
    auto& keys = N(leaf).keys;
    auto pos = std::lower_bound(keys.begin(), keys.end(), k);
    if (pos != keys.end() && *pos == k) return;  // already present
    keys.insert(pos, k);
    if (keys.size() <= kMaxKeys) return;
    SplitUp(leaf, path);
  }

  bool Delete(Key k) {
    PageId leaf = Descend(k, nullptr, false, /*leaf_read=*/false);
    auto& keys = N(leaf).keys;
    auto pos = std::lower_bound(keys.begin(), keys.end(), k);
    if (pos == keys.end() || *pos != k) {
      io_.Read(leaf);
      return false;
    }
    io_.Write(leaf);
    keys.erase(pos);
    return true;
  }

  // Counts keys in [lo, hi]; follows the leaf chain while the whole leaf is <= hi.
  long Scan(Key lo, Key hi) {
    PageId leaf = Descend(lo, nullptr, true);
    long count = 0;
    for (;;) {
      const Node& n = N(leaf);
      bool all_le_hi = true;
      for (Key k : n.keys) {
        if (k > hi) {
          all_le_hi = false;
          break;
        }
        if (k >= lo) ++count;
      }
      if (!all_le_hi || n.next == 0) break;
      leaf = n.next;
      io_.Read(leaf);
    }
    range_keys_ += count;
    return count;
  }

  // btree,<height>,<nodes>,<leaf_splits>,<internal_splits>,<gets_found>,<range_keys>,<accesses>
  std::string StructureLine() const {
    char buf[200];
    std::snprintf(buf, sizeof buf, "btree,%d,%zu,%ld,%ld,%ld,%ld,%ld", height_,
                  nodes_.size() - 1, leaf_splits_, internal_splits_, gets_found_,
                  range_keys_, io_.Accesses());
    return buf;
  }

 private:
  struct Node {
    bool leaf = true;
    std::vector<Key> keys;
    std::vector<PageId> children;  // internal: keys.size()+1 children
    PageId next = 0;               // leaf: next leaf (0 = none)
  };

  Node& N(PageId p) { return *nodes_[static_cast<std::size_t>(p)]; }

  PageId NewNode(bool leaf) {
    nodes_.push_back(std::make_unique<Node>());
    nodes_.back()->leaf = leaf;
    return static_cast<PageId>(nodes_.size() - 1);
  }

  // Walk root -> leaf, reading every internal node. The leaf itself is read
  // here only when read_leaf is true (Get, Scan); writers touch it themselves.
  PageId Descend(Key k, std::vector<PageId>* path, bool read_leaf, bool leaf_read = true) {
    PageId cur = root_;
    while (!N(cur).leaf) {
      io_.Read(cur);
      if (path) path->push_back(cur);
      const auto& keys = N(cur).keys;
      std::size_t idx = std::upper_bound(keys.begin(), keys.end(), k) - keys.begin();
      cur = N(cur).children[idx];  // idx = number of keys <= k
    }
    if (read_leaf && leaf_read) io_.Read(cur);
    return cur;
  }

  void SplitUp(PageId leaf, std::vector<PageId>& path) {
    // leaf split: left keeps 3 keys, new right leaf takes the last 2
    PageId right = NewNode(true);
    Node& l = N(leaf);
    Node& r = N(right);
    r.keys.assign(l.keys.begin() + 3, l.keys.end());
    l.keys.resize(3);
    r.next = l.next;
    l.next = right;
    Key sep = r.keys.front();  // copied up
    ++leaf_splits_;
    io_.Write(right);

    PageId left = leaf;
    for (;;) {
      if (path.empty()) {  // root split: new root with one key
        PageId root = NewNode(false);
        N(root).keys = {sep};
        N(root).children = {left, right};
        root_ = root;
        ++height_;
        io_.Write(root);
        return;
      }
      PageId parent = path.back();
      path.pop_back();
      io_.Write(parent);
      Node& p = N(parent);
      std::size_t pos = std::find(p.children.begin(), p.children.end(), left) - p.children.begin();
      p.keys.insert(p.keys.begin() + pos, sep);
      p.children.insert(p.children.begin() + pos + 1, right);
      if (p.keys.size() <= kMaxKeys) return;
      // internal split: left keeps 2 keys, middle key moves up, right gets last 2
      PageId nr = NewNode(false);
      Node& pp = N(parent);
      Node& rr = N(nr);
      Key mid = pp.keys[2];
      rr.keys.assign(pp.keys.begin() + 3, pp.keys.end());
      rr.children.assign(pp.children.begin() + 3, pp.children.end());
      pp.keys.resize(2);
      pp.children.resize(3);
      ++internal_splits_;
      io_.Write(nr);
      sep = mid;
      left = parent;
      right = nr;
    }
  }

  PageAccessor& io_;
  std::vector<std::unique_ptr<Node>> nodes_;
  PageId root_ = 0;
  int height_ = 1;
  long leaf_splits_ = 0, internal_splits_ = 0, gets_found_ = 0, range_keys_ = 0;
};

}  // namespace pf
