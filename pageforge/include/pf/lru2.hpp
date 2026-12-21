#pragma once
#include <cassert>
#include <set>
#include <tuple>
#include <unordered_map>

#include "pf/policy.hpp"

namespace pf {

// LRU-2. Time = 0-based index of the access (every access calls RecordAccess
// exactly once, so an internal counter equals the trace line number).
// Victim order: pages with < 2 accesses first (earliest first access first),
// then the page whose 2nd most recent access is oldest. History is dropped on
// eviction. An ordered set keyed by (class, time) gives O(log n) per access.
class Lru2Policy : public Policy {
 public:
  void RecordAccess(PageId page) override {
    const long now = clock_++;
    auto it = hist_.find(page);
    if (it == hist_.end()) {
      Hist h{now, -1};
      hist_[page] = h;
      order_.insert(KeyOf(h, page));
      return;
    }
    order_.erase(KeyOf(it->second, page));
    it->second.prev = it->second.last;
    it->second.last = now;
    order_.insert(KeyOf(it->second, page));
  }
  PageId Evict() override {
    assert(!order_.empty());
    return std::get<2>(*order_.begin());
  }
  void Remove(PageId page) override {
    auto it = hist_.find(page);
    if (it == hist_.end()) return;
    order_.erase(KeyOf(it->second, page));
    hist_.erase(it);
  }
  std::size_t Size() const override { return hist_.size(); }

 private:
  struct Hist {
    long last;  // most recent access time
    long prev;  // 2nd most recent, -1 if the page was accessed only once
  };
  using Key = std::tuple<int, long, PageId>;
  static Key KeyOf(const Hist& h, PageId p) {
    // class 0: fewer than 2 accesses, ordered by first (= only) access
    // class 1: ordered by the 2nd most recent access
    return h.prev < 0 ? Key{0, h.last, p} : Key{1, h.prev, p};
  }
  long clock_ = 0;
  std::unordered_map<PageId, Hist> hist_;
  std::set<Key> order_;
};

}  // namespace pf
