#pragma once

#include <cstring>

#include "position.hpp"
#include "types.hpp"

namespace uvn::chess::movegen {

/// THIS CLASS IS USED BY THE PERFT UTILITY
/// TO COUNT MOVES AT THE LEAF NODES.
class MoveCount
{
  // a reference to a position object.
  const Position& pos__;

  // the total number of moves
  // generated so far.
  uint32_t count__;

protected:

  // our utilities for counting moves.

  template<MoveType mt, Direction>
  void push(BitBoard b)
  {
    count__ += mt == PROMOTION ? b.count() * 4 : b.count();
  }

  template<MoveType>
  void push(Square, Square) { count__++; }
  void push(Square, BitBoard b) { count__ += b.count(); }

public:

  /// @brief this member function returns the number
  ///  of moves that have been generated so far.
  signed operator()() const
  {
    return count__;
  }

  /// @brief constructor initializes the MoveCount
  /// with a position object.
  MoveCount(const Position& pos)
    : pos__(pos)
    , count__(0)
  {}
};

} // namespace uvn::chess::movegen
