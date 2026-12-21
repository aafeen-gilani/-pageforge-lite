#pragma once
#include <string>
#include <vector>

#include "pf/buffer_pool.hpp"

namespace pf {

// Every page touch of an index goes through here: it is counted, optionally
// recorded for --dump, and forwarded to the buffer pool as one access.
class PageAccessor {
 public:
  explicit PageAccessor(BufferPool& pool, std::vector<std::string>* dump = nullptr)
      : pool_(pool), dump_(dump) {}
  void Read(PageId p) { Touch(p, false); }
  void Write(PageId p) { Touch(p, true); }
  long Accesses() const { return accesses_; }

 private:
  void Touch(PageId p, bool w) {
    ++accesses_;
    if (dump_) dump_->push_back(std::to_string(p) + (w ? " W" : " R"));
    pool_.Access(p, w);
  }
  BufferPool& pool_;
  std::vector<std::string>* dump_;
  long accesses_ = 0;
};

}  // namespace pf
