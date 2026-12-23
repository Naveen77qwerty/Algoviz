#pragma once
#include <cstdio>
#include <string>
#include <unistd.h>

namespace algoviz {

// What `run` prints, for the reference programs that print their answer instead of returning it.
template <class Run>
std::string Captured(Run run) {
  std::fflush(stdout);
  std::FILE* file = std::tmpfile();
  const int saved = dup(1);
  dup2(fileno(file), 1);
  run();
  std::fflush(stdout);
  dup2(saved, 1);
  close(saved);
  std::string out;
  std::rewind(file);
  for (int c; (c = std::fgetc(file)) != EOF;) out += static_cast<char>(c);
  std::fclose(file);
  return out;
}

}  // namespace algoviz
