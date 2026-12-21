#pragma once
#include <cassert>
#include <unordered_map>
#include <vector>

#include "pf/policy.hpp"

namespace pf {

// Clock (second chance). N frames in a ring, one reference bit each.
// Free frames are filled in order 0,1,2,...; the hand starts at frame 0.
// Evict() only finds the victim (hand stays on the victim's frame). Remove()
// frees that frame. The next RecordAccess() of a new page reuses the freed
// frame and moves the hand one step past it.
class ClockPolicy : public Policy {
 public:
  // The ring grows as frames are filled (they are filled in order 0,1,2,...),
  // so a huge <frames> argument does not allocate memory it never uses.
  explicit ClockPolicy(std::size_t frames) : n_(frames) { assert(frames > 0); }

  void RecordAccess(PageId page) override {
    auto it = where_.find(page);
    if (it != where_.end()) {  // hit: set reference bit
      ref_[it->second] = 1;
      return;
    }
    std::size_t slot;
    if (freed_ != kNone) {  // frame vacated by the last eviction
      slot = freed_;
      freed_ = kNone;
      hand_ = (slot + 1) % n_;
    } else {  // pool still filling: next free frame in order
      slot = where_.size();
      assert(slot < n_ && slot == page_.size());
      page_.push_back(0);
      used_.push_back(0);
      ref_.push_back(0);
    }
    page_[slot] = page;
    used_[slot] = 1;
    ref_[slot] = 1;
    where_[page] = slot;
  }

  PageId Evict() override {
    assert(where_.size() == n_);
    while (ref_[hand_]) {  // give a second chance
      ref_[hand_] = 0;
      hand_ = (hand_ + 1) % n_;
    }
    return page_[hand_];
  }

  void Remove(PageId page) override {
    auto it = where_.find(page);
    if (it == where_.end()) return;
    used_[it->second] = 0;
    freed_ = it->second;
    where_.erase(it);
  }

  std::size_t Size() const override { return where_.size(); }

 private:
  static constexpr std::size_t kNone = static_cast<std::size_t>(-1);
  std::size_t n_;
  std::vector<PageId> page_;
  std::vector<char> used_, ref_;
  std::unordered_map<PageId, std::size_t> where_;
  std::size_t hand_ = 0;
  std::size_t freed_ = kNone;
};

}  // namespace pf
