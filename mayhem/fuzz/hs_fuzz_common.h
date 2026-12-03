// Shared setup for the habitat-sim harnesses.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <unistd.h>

#include "esp/core/Check.h"
#include "esp/core/Logging.h"

namespace hsfuzz {

// ESP_CHECK reports invalid *user input* (habitat's Python bindings turn it into a Python
// exception through this hook); make it a C++ exception the harness catches, so a rejected
// file is not reported as a crash. CORRADE_ASSERT / CORRADE_INTERNAL_ASSERT still abort.
[[noreturn]] inline void throwCheck(const char* msg) {
  throw std::runtime_error(msg);
}

inline void init() {
  static bool done = false;
  if (done) return;
  done = true;
  setenv("HABITAT_SIM_LOG", "quiet", 1);
  esp::core::throwInPython = throwCheck;
  static esp::logging::LoggingContext ctx;
}

// The parsers take a path: write the input to a per-process file under $TMPDIR, keeping the
// suffix the loader dispatches on. Rewritten (truncated) for every input.
inline std::string writeInput(const uint8_t* data, size_t size, const char* suffix) {
  const char* tmp = getenv("TMPDIR");
  std::string path = std::string(tmp && *tmp ? tmp : "/tmp") + "/hsfuzz-" +
                     std::to_string(getpid()) + suffix;
  FILE* f = fopen(path.c_str(), "wb");
  if (!f) abort();
  if (size) fwrite(data, 1, size, f);
  fclose(f);
  return path;
}

}  // namespace hsfuzz
