#pragma once
#include <cassert>
#include <list>
#include <unordered_map>

#include "pf/policy.hpp"

namespace pf {

// Least Recently Used. Front of the list = most recent, back = victim.
class LruPolicy : public Policy {
 public:
  void RecordAccess(PageId page) override {
    auto it = pos_.find(page);
    if (it != pos_.end()) {
      order_.splice(order_.begin(), order_, it->second);  // move to front
    } else {
      order_.push_front(page);
      pos_[page] = order_.begin();
    }
  }
  PageId Evict() override {
    assert(!order_.empty());
    return order_.back();
  }
  void Remove(PageId page) override {
    auto it = pos_.find(page);
    if (it == pos_.end()) return;
    order_.erase(it->second);
    pos_.erase(it);
  }
  std::size_t Size() const override { return order_.size(); }

 private:
  std::list<PageId> order_;
  std::unordered_map<PageId, std::list<PageId>::iterator> pos_;
};

}  // namespace pf
