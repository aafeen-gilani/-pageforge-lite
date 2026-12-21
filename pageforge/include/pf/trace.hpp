#pragma once
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "pf/buffer_pool.hpp"
#include "pf/policy_factory.hpp"

namespace pf {

// Runs a trace file ("<page_id> <R|W>" per line, '#' comments) through a pool.
// Throws std::runtime_error on bad input.
inline BufferPool RunTrace(const std::string& path, std::size_t frames,
                           const std::string& policy) {
  if (frames == 0) throw std::runtime_error("frames must be at least 1");
  auto pol = MakePolicy(policy, frames);
  if (!pol) throw std::runtime_error("unknown policy '" + policy + "' (lru|clock|lru2|arc)");
  std::ifstream in(path);
  if (!in) throw std::runtime_error("cannot open trace file " + path);
  BufferPool pool(policy, frames, std::move(pol));
  std::string line;
  long lineno = 0;
  while (std::getline(in, line)) {
    ++lineno;
    std::size_t s = line.find_first_not_of(" \t\r");
    if (s == std::string::npos || line[s] == '#') continue;
    std::istringstream ss(line);
    PageId page;
    std::string op, extra;
    // exactly "<page_id> <R|W>": reject "1 RW", "1 Rx", "1 R 7", "1.5 R" etc.
    if (!(ss >> page >> op) || (op != "R" && op != "W") || (ss >> extra))
      throw std::runtime_error("bad trace line " + std::to_string(lineno) + ": " + line);
    pool.Access(page, op == "W");
  }
  return pool;
}

}  // namespace pf
