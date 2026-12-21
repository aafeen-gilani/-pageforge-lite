#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string>

#include "pf/index_runner.hpp"

int main(int argc, char** argv) {
  bool dump = false;
  if (argc == 6 && std::string(argv[5]) == "--dump") dump = true;
  else if (argc != 5) {
    std::fprintf(stderr,
                 "usage: %s <ops_file> <hash|btree> <frames> <lru|clock|lru2|arc> [--dump]\n",
                 argv[0]);
    return 2;
  }
  try {
    char* end = nullptr;
    errno = 0;
    const char* arg = argv[3];
    long frames = std::strtol(arg, &end, 10);
    if (end == arg || *end != '\0' || errno == ERANGE || frames < 1) {
      std::fprintf(stderr, "error: frames must be a positive integer\n");
      return 2;
    }
    pf::IndexResult r =
        pf::RunIndex(argv[1], argv[2], static_cast<std::size_t>(frames), argv[4], dump);
    for (const auto& l : r.dump) std::printf("%s\n", l.c_str());
    std::printf("%s\n%s\n", r.structure_line.c_str(), r.pool_line.c_str());
  } catch (const std::exception& e) {
    std::fprintf(stderr, "error: %s\n", e.what());
    return 1;
  }
  return 0;
}
