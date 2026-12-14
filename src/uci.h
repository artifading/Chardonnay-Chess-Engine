#pragma once

#include <iosfwd>
#include <string>

#include "position.h"

namespace chardonnay {

// Universal Chess Interface front end: reads commands from `in`, writes replies to `out`.
// Taking streams (rather than using std::cin/std::cout directly) keeps it unit-testable.
class Uci {
 public:
  Uci(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

  // Processes commands until "quit" or end of input.
  void loop();

  // Handles one command line. Returns false when the engine should exit.
  bool handle(const std::string& line);

 private:
  void cmd_position(std::istringstream& args);
  void cmd_go(std::istringstream& args);

  std::istream& in_;
  std::ostream& out_;
  Position pos_;
};

}  // namespace chardonnay
