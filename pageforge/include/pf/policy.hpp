#pragma once
#include <cstddef>

#include "pf/types.hpp"

namespace pf {

// Common interface of all replacement policies (Table 1 of the brief).
// The buffer pool drives a policy like this on every access:
//   hit  : RecordAccess(page)
//   miss : OnMiss(page); [if pool full: v = Evict(); Remove(v);] RecordAccess(page)
// OnMiss is an optional hook with an empty default. Only ARC needs it, because
// its choice of victim depends on the page being requested (ghost-list hit).
// Every other policy ignores it, so the main loop is identical for all policies.
class Policy {
 public:
  virtual ~Policy() = default;
  virtual void OnMiss(PageId /*page*/) {}
  virtual void RecordAccess(PageId page) = 0;  // hit on resident page, or page just loaded
  virtual PageId Evict() = 0;                  // choose victim (pool is full)
  virtual void Remove(PageId page) = 0;        // forget the evicted page
  virtual std::size_t Size() const = 0;        // pages tracked as resident
};

}  // namespace pf
