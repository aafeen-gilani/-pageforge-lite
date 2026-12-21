#include <gtest/gtest.h>

#include <algorithm>

#include "pf/trace.hpp"

using namespace pf;
static const std::string kTiny = std::string(PF_DATA_DIR) + "/traces/tiny.trace";

struct Expected {
  const char* policy;
  long hits, misses, evictions, writebacks;
  const char* ratio;
};

// Table 5 of the brief: tiny.trace with 3 frames.
TEST(Tiny, MatchesTable5) {
  const Expected table[] = {{"lru", 4, 20, 17, 4, "0.1667"},
                            {"clock", 3, 21, 18, 4, "0.1250"},
                            {"lru2", 9, 15, 12, 3, "0.3750"},
                            {"arc", 6, 18, 15, 4, "0.2500"}};
  for (const auto& e : table) {
    BufferPool pool = RunTrace(kTiny, 3, e.policy);
    char want[128];
    std::snprintf(want, sizeof want, "%s,3,%ld,%ld,%ld,%ld,%s", e.policy, e.hits, e.misses,
                  e.evictions, e.writebacks, e.ratio);
    EXPECT_EQ(pool.Line(), want) << e.policy;
  }
}

TEST(Invariants, HoldOnAllTraces) {
  for (const char* t : {"zipf_reads", "scan_pollution", "mixed"})
    for (std::size_t f : {32u, 128u})
      for (const char* p : {"lru", "clock", "lru2", "arc"}) {
        auto s = RunTrace(std::string(PF_DATA_DIR) + "/traces/" + t + ".trace", f, p).Stats();
        EXPECT_EQ(s.misses - s.evictions, std::min<long>(static_cast<long>(f), s.misses))
            << t << " " << f << " " << p;  // pool fills once, then every miss evicts
        EXPECT_LE(s.writebacks, s.evictions);
      }
}

TEST(Lru, EvictsLeastRecent) {
  LruPolicy l;
  l.RecordAccess(1); l.RecordAccess(2); l.RecordAccess(3);
  l.RecordAccess(1);
  EXPECT_EQ(l.Evict(), 2);
  l.Remove(2);
  EXPECT_EQ(l.Size(), 2u);
  EXPECT_EQ(l.Evict(), 3);
}

TEST(Clock, SecondChanceAndHandPosition) {
  ClockPolicy c(3);
  c.RecordAccess(1); c.RecordAccess(2); c.RecordAccess(3);  // all bits 1, hand 0
  PageId v = c.Evict();  // clears bits of 1,2,3, wraps, victim = page 1
  EXPECT_EQ(v, 1);
  c.Remove(v);
  c.RecordAccess(4);  // takes frame 0, hand -> frame 1
  c.RecordAccess(3);  // hit: bit of 3 set
  EXPECT_EQ(c.Evict(), 2);  // frame 1 has bit 0
}

TEST(Lru2, PagesWithOneAccessGoFirst) {
  Lru2Policy p;
  p.RecordAccess(1); p.RecordAccess(2); p.RecordAccess(1);  // 1 has 2 accesses, 2 has one
  p.RecordAccess(3);
  EXPECT_EQ(p.Evict(), 2);  // earliest first access among single-access pages
  p.Remove(2);
  EXPECT_EQ(p.Evict(), 3);
  p.Remove(3);
  EXPECT_EQ(p.Evict(), 1);
}

TEST(Lru2, SecondMostRecentDecides) {
  Lru2Policy p;
  p.RecordAccess(1);  // t0
  p.RecordAccess(2);  // t1
  p.RecordAccess(2);  // t2   (2: prev=1)
  p.RecordAccess(1);  // t3   (1: prev=0)
  p.RecordAccess(1);  // t4   (1: prev=3)
  EXPECT_EQ(p.Evict(), 2);  // prev(2)=1 is older than prev(1)=3
}

TEST(Arc, GhostHitAdaptsPAndLoadsIntoT2) {
  BufferPool pool("arc", 2, std::make_unique<ArcPolicy>(2));
  // 1,2 -> T1; hit 1 -> T2; 3 misses and REPLACE sends 2 (LRU of T1) to B1.
  for (PageId x : {1, 2, 1, 3}) pool.Access(x, false);
  EXPECT_EQ(pool.Stats().evictions, 1);
  pool.Access(2, false);  // B1 ghost hit: counted as a miss, p grows, 2 goes to T2
  EXPECT_EQ(pool.Stats().misses, 4);
  pool.Access(2, false);  // now a plain hit
  EXPECT_EQ(pool.Stats().hits, 2);
}

TEST(Arc, DropsT1WhenB1EmptyAndT1Full) {
  ArcPolicy a(2);
  for (PageId x : {1, 2}) { a.OnMiss(x); a.RecordAccess(x); }  // T1 = {2,1}
  a.OnMiss(3);                                                 // |T1| = c, B1 empty
  EXPECT_EQ(a.Evict(), 1);
  a.Remove(1);
  a.RecordAccess(3);
  EXPECT_EQ(a.ListSize(ArcPolicy::B1), 0u);  // dropped, no ghost
  EXPECT_EQ(a.Size(), 2u);
}

TEST(Trace, RejectsMalformedLines) {
  for (const char* bad : {"1 RW\n", "2 Rx\n", "3 R 9\n", "1.5 R\n", "4 r\n", "5\n"}) {
    std::string path = ::testing::TempDir() + "pf_bad.trace";
    std::ofstream(path) << bad;
    EXPECT_THROW(RunTrace(path, 3, "lru"), std::runtime_error) << bad;
  }
}

TEST(Clock, HugeFrameCountDoesNotPreallocate) {
  ClockPolicy c(static_cast<std::size_t>(1) << 40);  // would be terabytes if preallocated
  c.RecordAccess(7);
  EXPECT_EQ(c.Size(), 1u);
}
