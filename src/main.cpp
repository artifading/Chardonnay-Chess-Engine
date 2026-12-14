#include <iostream>

#include "uci.h"

int main() {
  std::ios::sync_with_stdio(false);
  chardonnay::Uci uci(std::cin, std::cout);
  uci.loop();
  return 0;
}
