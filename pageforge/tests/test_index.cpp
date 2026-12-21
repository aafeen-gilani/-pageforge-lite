#include <gtest/gtest.h>

#include <fstream>

#include "pf/index_runner.hpp"

using namespace pf;
static const std::string kDir = PF_DATA_DIR;

static std::vector<std::string> ReadExpected(const std::string& path) {
  std::ifstream in(path);
  std::vector<std::string> v;
  std::string l;
  while (std::getline(in, l))
    if (!l.empty() && l[0] != '#') v.push_back(l);
  return v;
}

TEST(HashIndex, TinyDumpAndStructure) {
  auto r = RunIndex(kDir + "/traces/idx_tiny_hash.ops", "hash", 3, "lru", true);
  EXPECT_EQ(r.dump, ReadExpected(kDir + "/expected/idx_tiny_hash_page_accesses.txt"));
  EXPECT_EQ(r.structure_line, "hash,3,4,2,2,1,30");
}

TEST(BTreeIndex, TinyDumpAndStructure) {
  auto r = RunIndex(kDir + "/traces/idx_tiny_btree.ops", "btree", 3, "lru", true);
  EXPECT_EQ(r.dump, ReadExpected(kDir + "/expected/idx_tiny_btree_page_accesses.txt"));
  EXPECT_EQ(r.structure_line, "btree,3,9,5,1,1,8,56");
}

TEST(Index, PolicyDoesNotChangeStructure) {
  for (const char* idx : {"hash", "btree"}) {
    std::string base;
    for (const char* p : {"lru", "clock", "lru2", "arc"}) {
      auto r = RunIndex(kDir + "/traces/idx_point.ops", idx, 32, p, false);
      if (base.empty()) base = r.structure_line;
      EXPECT_EQ(r.structure_line, base) << idx << " " << p;
      EXPECT_EQ(r.stats.hits + r.stats.misses, std::stol(base.substr(base.rfind(',') + 1)));
    }
  }
}

TEST(HashIndex, RejectsRangeScan) {
  EXPECT_THROW(RunIndex(kDir + "/traces/idx_range.ops", "hash", 32, "lru", false),
               std::runtime_error);
}

static std::string WriteTmp(const std::string& name, const std::string& body) {
  std::string path = ::testing::TempDir() + name;
  std::ofstream(path) << body;
  return path;
}

TEST(Index, RejectsMalformedOpsLines) {
  for (const char* bad : {"I 1.5\n", "G 2abc\n", "I 5 6\n", "S 5\n", "X 5\n", "I\n",
                          "I 99999999999999999999\n"}) {
    auto p = WriteTmp("pf_bad.ops", bad);
    EXPECT_THROW(RunIndex(p, "btree", 3, "lru", false), std::runtime_error) << bad;
  }
  auto ok = WriteTmp("pf_ok.ops", "# c\n\nI -5\nI 7\r\nS -10 10\nG -5\n");
  EXPECT_EQ(RunIndex(ok, "btree", 3, "lru", false).structure_line, "btree,1,1,0,0,1,2,4");
}

TEST(HashIndex, DepthGuardInsteadOfRunawayDirectory) {
  // 0, 2^40, 2^41, 2^42, 2^43 agree on their low 40 bits: without the guard the
  // directory would try to reach 2^41 slots.
  auto p = WriteTmp("pf_deep.ops",
                    "I 0\nI 1099511627776\nI 2199023255552\nI 4398046511104\nI 8796093022208\n");
  EXPECT_THROW(RunIndex(p, "hash", 3, "lru", false), std::runtime_error);
}
