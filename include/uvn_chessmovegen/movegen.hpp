#pragma once

#include "position.hpp"

namespace uvn::chess::movegen {

/// THE MOVE-GENERATOR CLASS WHICH GENERATES ALL LEGAL
/// MOVES GIVEN A CHESS POSITION.
template<class WhatToDoWithMove>
class MoveGenerator : public WhatToDoWithMove
{

private:

  // a read-only reference to the position
  // object under consideration.
  const Position& brd__;

  // BitBoard contains all squares between king's square
  // enemy pieces that diagonally pin a friendly piece to
  // the king, with the pinner's square included.
  BitBoard cross_pin__ =0;

  // BitBoard contains all squares between king's square
  // enemy pieces that horizontally/vertically pin a friendly
  // piece to the king, with the pinner's square included.
  BitBoard star_pin__ =0;

  // a BitBoard of all occupied squares on the board.
  BitBoard occ__;

  // all squares occupied by friendly pieces.
  BitBoard friends__;

  // all squares occupied by enemy pieces.
  BitBoard foes__;

  // a BitBoard of the en-passant square if there is any. if the
  // there is a possible enpassant capture, then the square of the
  // en-passant will be set in the BitBoard while others will not.
  BitBoard ep__;

  // if we are not in check, then this BitBoard will always be empty.
  // otherwise it will contain the square of the checker(s). it will also contain
  // rays from the king's square to the checker if it is a slider. this BitBoard
  // is very essential for pruning our moves to legality.
  BitBoard check_mask__;

  // true if there is more than one enemy
  // piece checking our king.
  bool double_checked__;

private:

  /// this member function is tasked with generating
  /// moves for all pieces.
  template<uint8_t>
  void generate();

  /// calls the main generator function generate() which in turn
  /// calls the generator functions for all pieces.
  void generate();

public:

  /// constructor initializes members before calling
  /// the generator function.
  MoveGenerator(const Position&);
};

} // namespace uvn::chess::movegen
