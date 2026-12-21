#pragma once
#include <cstdio>
#include <memory>
#include <string>
#include <unordered_map>

#include "pf/policy.hpp"

namespace pf {

struct PoolStats {
  long hits = 0, misses = 0, evictions = 0, writebacks = 0;
  double HitRatio() const {
    long n = hits + misses;
    return n ? static_cast<double>(hits) / n : 0.0;
  }
};

// Buffer pool simulator: only tracks which page ids are resident and dirty.
// The main loop is the same for every policy.
class BufferPool {
 public:
  BufferPool(std::string policy_name, std::size_t frames, std::unique_ptr<Policy> policy)
      : name_(std::move(policy_name)), frames_(frames), policy_(std::move(policy)) {}

  void Access(PageId page, bool write) {
    auto it = dirty_.find(page);
    if (it != dirty_.end()) {  // hit
      ++stats_.hits;
      policy_->RecordAccess(page);
      if (write) it->second = true;
      return;
    }
    ++stats_.misses;  // miss
    policy_->OnMiss(page);
    if (dirty_.size() >= frames_) {
      PageId victim = policy_->Evict();
      policy_->Remove(victim);
      ++stats_.evictions;
      auto v = dirty_.find(victim);
      if (v->second) ++stats_.writebacks;  // dirty page written back, flag cleared
      dirty_.erase(v);
    }
    dirty_[page] = write;
    policy_->RecordAccess(page);
  }

  const PoolStats& Stats() const { return stats_; }
  std::size_t Frames() const { return frames_; }

  // <policy>,<frames>,<hits>,<misses>,<evictions>,<writebacks>,<hit_ratio>
  std::string Line() const {
    char buf[256];
    std::snprintf(buf, sizeof buf, "%s,%zu,%ld,%ld,%ld,%ld,%.4f", name_.c_str(), frames_,
                  stats_.hits, stats_.misses, stats_.evictions, stats_.writebacks,
                  stats_.HitRatio());
    return buf;
  }

 private:
  std::string name_;
  std::size_t frames_;
  std::unique_ptr<Policy> policy_;
  std::unordered_map<PageId, bool> dirty_;  // resident pages -> dirty flag
  PoolStats stats_;
};

}  // namespace pf
