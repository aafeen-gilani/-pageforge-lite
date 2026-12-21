#pragma once
#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "pf/btree_index.hpp"
#include "pf/hash_index.hpp"
#include "pf/policy_factory.hpp"

namespace pf {

struct IndexResult {
  std::string structure_line;
  std::string pool_line;
  PoolStats stats;
  std::vector<std::string> dump;  // filled only when dump == true
};

// Reads one whole integer token. "1.5", "2abc" or an out-of-range number is an
// error instead of being silently truncated to 1 / 2 / INT64_MAX.
inline bool ReadKey(std::istream& in, Key& out) {
  std::string t;
  if (!(in >> t)) return false;
  errno = 0;
  char* end = nullptr;
  long long v = std::strtoll(t.c_str(), &end, 10);
  if (end == t.c_str() || *end != '\0' || errno == ERANGE) return false;
  out = static_cast<Key>(v);
  return true;
}

// Runs an operations file (I/G/D/S lines) on one index through a buffer pool.
inline IndexResult RunIndex(const std::string& ops_path, const std::string& kind,
                            std::size_t frames, const std::string& policy, bool dump) {
  if (kind != "hash" && kind != "btree")
    throw std::runtime_error("index type must be hash or btree");
  if (frames == 0) throw std::runtime_error("frames must be at least 1");
  auto pol = MakePolicy(policy, frames);
  if (!pol) throw std::runtime_error("unknown policy '" + policy + "' (lru|clock|lru2|arc)");
  std::ifstream in(ops_path);
  if (!in) throw std::runtime_error("cannot open ops file " + ops_path);

  IndexResult res;
  BufferPool pool(policy, frames, std::move(pol));
  PageAccessor io(pool, dump ? &res.dump : nullptr);
  HashIndex hash(io);
  BTreeIndex btree(io);
  const bool is_hash = kind == "hash";

  std::string line;
  long lineno = 0;
  while (std::getline(in, line)) {
    ++lineno;
    std::size_t s = line.find_first_not_of(" \t\r");
    if (s == std::string::npos || line[s] == '#') continue;
    std::istringstream ss(line);
    std::string tok, extra;
    Key a = 0, b = 0;
    bool ok = static_cast<bool>(ss >> tok) && tok.size() == 1;
    const char op = ok ? tok[0] : '?';
    if (ok) ok = ReadKey(ss, a);
    if (ok && op == 'S') ok = ReadKey(ss, b);
    if (ok && (ss >> extra)) ok = false;  // trailing tokens, e.g. "I 5 6"
    if (!ok) throw std::runtime_error("bad ops line " + std::to_string(lineno) + ": " + line);
    switch (op) {
      case 'I': is_hash ? hash.Insert(a) : btree.Insert(a); break;
      case 'G': is_hash ? (void)hash.Get(a) : (void)btree.Get(a); break;
      case 'D': is_hash ? (void)hash.Delete(a) : (void)btree.Delete(a); break;
      case 'S':
        if (is_hash)
          throw std::runtime_error("range scan (line " + std::to_string(lineno) +
                                   ") is not supported by the hash index");
        btree.Scan(a, b);
        break;
      default:
        throw std::runtime_error("unknown operation on line " + std::to_string(lineno) + ": " + line);
    }
  }
  res.structure_line = is_hash ? hash.StructureLine() : btree.StructureLine();
  res.pool_line = pool.Line();
  res.stats = pool.Stats();
  return res;
}

}  // namespace pf
