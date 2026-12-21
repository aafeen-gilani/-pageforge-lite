#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "pf/page_accessor.hpp"

namespace pf {

// Extendible hash. Directory = page 0, each bucket = one page (4 keys max).
// hash(k) = k; the low global_depth bits choose the directory slot.
class HashIndex {
 public:
  static constexpr std::size_t kBucketSize = 4;
  // Guard: hash(k) = k, so keys that agree on many low bits (0, 2^40, 2^41, ...)
  // would keep doubling the directory until memory runs out (and 1 << 64 is UB).
  // 2^24 slots is far beyond the supplied workloads (idx_point needs depth 12).
  static constexpr int kMaxGlobalDepth = 24;

  explicit HashIndex(PageAccessor& io) : io_(io) {
    dir_ = {1, 2};  // global depth 1, buckets on pages 1 and 2
    buckets_[1].depth = 1;
    buckets_[2].depth = 1;
  }

  void Insert(Key k) {
    for (;;) {
      io_.Read(kDirPage);
      PageId bp = dir_[Slot(k)];
      Bucket& b = buckets_[bp];
      if (std::find(b.keys.begin(), b.keys.end(), k) != b.keys.end()) {
        io_.Write(bp);  // key already present
        return;
      }
      if (b.keys.size() < kBucketSize) {
        io_.Write(bp);
        b.keys.push_back(k);
        return;
      }
      Split(bp);  // then retry from R directory
    }
  }

  bool Get(Key k) {
    io_.Read(kDirPage);
    PageId bp = dir_[Slot(k)];
    io_.Read(bp);
    const auto& keys = buckets_[bp].keys;
    bool found = std::find(keys.begin(), keys.end(), k) != keys.end();
    if (found) ++gets_found_;
    return found;
  }

  bool Delete(Key k) {  // no merging, directory never shrinks
    io_.Read(kDirPage);
    PageId bp = dir_[Slot(k)];
    auto& keys = buckets_[bp].keys;
    auto it = std::find(keys.begin(), keys.end(), k);
    if (it == keys.end()) {
      io_.Read(bp);
      return false;
    }
    io_.Write(bp);
    keys.erase(it);
    return true;
  }

  // hash,<global_depth>,<buckets>,<splits>,<doublings>,<gets_found>,<accesses>
  std::string StructureLine() const {
    char buf[160];
    std::snprintf(buf, sizeof buf, "hash,%d,%zu,%ld,%ld,%ld,%ld", gd_, buckets_.size(),
                  splits_, doublings_, gets_found_, io_.Accesses());
    return buf;
  }

 private:
  static constexpr PageId kDirPage = 0;
  struct Bucket {
    int depth = 1;
    std::vector<Key> keys;
  };

  std::size_t Slot(Key k) const {
    return static_cast<std::size_t>(static_cast<std::uint64_t>(k) & ((1ULL << gd_) - 1));
  }

  void Split(PageId old_page) {
    int ld = buckets_[old_page].depth;
    if (ld == gd_) {  // double the directory: new half copies the old half
      if (gd_ >= kMaxGlobalDepth)
        throw std::runtime_error("extendible hash: global depth would exceed " +
                                 std::to_string(kMaxGlobalDepth) +
                                 " (too many keys share their low bits)");
      std::vector<PageId> copy = dir_;
      dir_.insert(dir_.end(), copy.begin(), copy.end());
      ++gd_;
      ++doublings_;
    }
    PageId new_page = next_page_++;
    Bucket& oldb = buckets_[old_page];
    Bucket& newb = buckets_[new_page];  // stable reference (unordered_map)
    std::vector<Key> keep;
    for (Key k : oldb.keys)  // bit number ld (from 0) decides
      ((static_cast<std::uint64_t>(k) >> ld) & 1ULL ? newb.keys : keep).push_back(k);
    oldb.keys = std::move(keep);
    oldb.depth = newb.depth = ld + 1;
    for (std::size_t i = 0; i < dir_.size(); ++i)
      if (dir_[i] == old_page && ((i >> ld) & 1)) dir_[i] = new_page;
    ++splits_;
    io_.Write(old_page);
    io_.Write(new_page);
    io_.Write(kDirPage);
  }

  PageAccessor& io_;
  int gd_ = 1;
  std::vector<PageId> dir_;
  std::unordered_map<PageId, Bucket> buckets_;
  PageId next_page_ = 3;
  long splits_ = 0, doublings_ = 0, gets_found_ = 0;
};

}  // namespace pf
