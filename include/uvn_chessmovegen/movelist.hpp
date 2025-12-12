#pragma once

#include "position.hpp"
#include "types.hpp"

namespace uvn::chess::movegen {

/** A SIMPLE CLASS USED FOR THE EFFICIENT
  STORAGE OF GENERATED MOVES, AS WELL AS SUPPORT
  FOR RANGE-BASED ITERATION. **/
class MoveList
{

private:

  // a reference to a chess position.
  const Position& pos__;

  // our move list is actually a
  // C-style array of moves.
  Move16 list__[0xff];

  // pointer to the last element
  // of the move list.
  Move16 *last__;

protected:

  /// @brief function adds a move to the list with respect
  ///  to the specified origin square(from), and a BitBoard containing
  ///  all the destination squares.
  void push(Square from, BitBoard b)
  {
    for (Square to : b)
    {
      *last__++ = Move16(to | (from << 6));
    }
  }

  /// @brief adds the pawn moves to the list.
  template<MoveType mt, Direction d>
  void push(BitBoard b)
  {
    for (auto s : b)
    {
      // if this move is a promotion move, then make the
      // four(4) promotion moves.
      if constexpr (mt == PROMOTION)
      {
        *last__++ = Move16(s|((s-d)<<6)|mt|(KNIGHT<<13));
        *last__++ = Move16(s|((s-d)<<6)|mt|(BISHOP<<13));
        *last__++ = Move16(s|((s-d)<<6)|mt|(ROOK  <<13));
        *last__++ = Move16(s|((s-d)<<6)|mt|(QUEEN <<13));
      }
      else
      {
        *last__++ = Move16(s|((s-d)<<6)|mt);
      }
    }
  }

  /// @brief function adds a move to the list with respect
  ///  to the given origin and destination squares.
  template<MoveType mt>
  void push(Square from, Square to)
  {
    *last__++ = Move16(to | (from << 6) | mt);
  }

public:

  /// @brief returns a constant pointer to the end of the
  ///  move-list. support for range-based iterator.
  const Move16* end() const { return last__; }

  /// @brief returns a constant pointer to the beginning of
  ///  the move-list. support for range-based iterator.
  const Move16* begin() const { return list__; }

  /// @brief returns the number of moves generated
  ///  by the move-generator class.
  signed size() const { return last__ - list__; }

  /// @brief constructor
  MoveList(const Position& pos)
    : pos__(pos)
    , last__(list__)
  {}
};

} // namespace uvn::chess::movegen
