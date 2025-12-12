#pragma once

#include <cstdint>

#include "position.hpp"

namespace uvn::chess {

// our utility for debugging the move-generator

uint64_t perft(Position& pos, int depth);

} // namespace uvn::chess