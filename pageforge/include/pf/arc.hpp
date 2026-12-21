#pragma once
#include <algorithm>
#include <cassert>
#include <list>
#include <unordered_map>

#include "pf/policy.hpp"

namespace pf {

// ARC (Megiddo & Modha). c = frames, p = target size of T1 (kept as double).
// T1/T2 hold resident pages, B1/B2 are ghost lists (ids only). Front = MRU.
//
// Mapping onto the Policy interface:
//   OnMiss(x)       : cases II, III, IV bookkeeping (adapt p, trim ghost lists)
//   Evict()         : REPLACE - choose the victim (or the T1 page dropped in IV-A)
//   Remove(v)       : move victim to B1/B2 (or forget it entirely)
//   RecordAccess(x) : case I for resident pages; loads x into T1 or T2
class ArcPolicy : public Policy {
 public:
  explicit ArcPolicy(std::size_t frames) : c_(frames) { assert(frames > 0); }

  void OnMiss(PageId x) override {
    load_to_t2_ = in_b2_ = false;
    action_ = Action::kNone;
    miss_pending_ = true;
    auto it = where_.find(x);
    if (it != where_.end()) {  // x is in a ghost list (it is not resident)
      List w = it->second.list;
      if (w == B1) {  // case II
        double d = std::max(static_cast<double>(l_[B2].size()) / l_[B1].size(), 1.0);
        p_ = std::min(static_cast<double>(c_), p_ + d);
      } else {  // case III
        double d = std::max(static_cast<double>(l_[B1].size()) / l_[B2].size(), 1.0);
        p_ = std::max(0.0, p_ - d);
        in_b2_ = true;
      }
      l_[w].erase(it->second.pos);
      where_.erase(it);
      load_to_t2_ = true;
      return;
    }
    // case IV: x is in none of the four lists
    std::size_t l1 = l_[T1].size() + l_[B1].size();
    std::size_t l2 = l_[T2].size() + l_[B2].size();
    if (l1 == c_) {
      if (l_[T1].size() < c_) {
        DropLru(B1);  // IV-A: delete LRU of B1, then REPLACE
      } else {
        action_ = Action::kDropT1;  // B1 empty: LRU of T1 leaves the cache
      }
    } else if (l1 + l2 >= c_) {
      if (l1 + l2 == 2 * c_) DropLru(B2);  // IV-B
    }
  }

  void RecordAccess(PageId x) override {
    auto it = where_.find(x);
    if (it != where_.end() && (it->second.list == T1 || it->second.list == T2)) {
      Move(it, T2);  // case I: hit moves page to MRU of T2
      return;
    }
    if (!miss_pending_) OnMiss(x);  // direct use without the pool loop
    miss_pending_ = false;
    PushFront(load_to_t2_ ? T2 : T1, x);
    load_to_t2_ = false;
  }

  PageId Evict() override {
    assert(!l_[T1].empty() || !l_[T2].empty());
    if (action_ == Action::kDropT1) return l_[T1].back();
    // REPLACE(x, p)
    double t1 = static_cast<double>(l_[T1].size());
    bool from_t1 = !l_[T1].empty() && ((in_b2_ && t1 == p_) || t1 > p_);
    if (l_[T2].empty()) from_t1 = true;
    action_ = from_t1 ? Action::kToB1 : Action::kToB2;
    return from_t1 ? l_[T1].back() : l_[T2].back();
  }

  void Remove(PageId v) override {
    auto it = where_.find(v);
    if (it == where_.end()) return;
    if (action_ == Action::kDropT1) {
      l_[T1].erase(it->second.pos);
      where_.erase(it);
    } else if (action_ == Action::kToB1) {
      Move(it, B1);
    } else {
      Move(it, B2);
    }
    action_ = Action::kNone;
  }

  std::size_t Size() const override { return l_[T1].size() + l_[T2].size(); }

  // inspection helpers (used by tests / report)
  double P() const { return p_; }
  std::size_t ListSize(int which) const { return l_[which].size(); }
  enum List { T1 = 0, T2 = 1, B1 = 2, B2 = 3 };

 private:
  enum class Action { kNone, kDropT1, kToB1, kToB2 };
  struct Entry {
    List list;
    std::list<PageId>::iterator pos;
  };
  using Map = std::unordered_map<PageId, Entry>;

  void PushFront(List w, PageId x) {
    l_[w].push_front(x);
    where_[x] = Entry{w, l_[w].begin()};
  }
  void Move(Map::iterator it, List to) {
    PageId x = it->first;
    l_[it->second.list].erase(it->second.pos);
    l_[to].push_front(x);
    it->second = Entry{to, l_[to].begin()};
  }
  void DropLru(List w) {
    PageId x = l_[w].back();
    l_[w].pop_back();
    where_.erase(x);
  }

  std::size_t c_;
  double p_ = 0.0;
  std::list<PageId> l_[4];
  Map where_;
  Action action_ = Action::kNone;
  bool load_to_t2_ = false, in_b2_ = false, miss_pending_ = false;
};

}  // namespace pf
