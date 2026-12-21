#pragma once
#include <memory>
#include <string>

#include "pf/arc.hpp"
#include "pf/clock.hpp"
#include "pf/lru.hpp"
#include "pf/lru2.hpp"

namespace pf {

// Returns nullptr for an unknown policy name.
inline std::unique_ptr<Policy> MakePolicy(const std::string& name, std::size_t frames) {
  if (name == "lru") return std::make_unique<LruPolicy>();
  if (name == "clock") return std::make_unique<ClockPolicy>(frames);
  if (name == "lru2") return std::make_unique<Lru2Policy>();
  if (name == "arc") return std::make_unique<ArcPolicy>(frames);
  return nullptr;
}

}  // namespace pf
