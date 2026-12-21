#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string>

#include "pf/trace.hpp"

int main(int argc, char** argv) {
  if (argc != 4) {
    std::fprintf(stderr, "usage: %s <trace_file> <frames> <lru|clock|lru2|arc>\n", argv[0]);
    return 2;
  }
  try {
    char* end = nullptr;
    errno = 0;
    const char* arg = argv[2];
    long frames = std::strtol(arg, &end, 10);
    if (end == arg || *end != '\0' || errno == ERANGE || frames < 1) {
      std::fprintf(stderr, "error: frames must be a positive integer\n");
      return 2;
    }
    pf::BufferPool pool = pf::RunTrace(argv[1], static_cast<std::size_t>(frames), argv[3]);
    std::printf("%s\n", pool.Line().c_str());
  } catch (const std::exception& e) {
    std::fprintf(stderr, "error: %s\n", e.what());
    return 1;
  }
  return 0;
}
