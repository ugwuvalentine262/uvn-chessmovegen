#include "uvn_chessmovegen/movegen.hpp"
#include "uvn_chessmovegen/movecount.hpp"
#include "uvn_chessmovegen/movelist.hpp"
#include "uvn_chessmovegen/tables.hpp"

namespace uvn::chess::movegen {

/// @brief board status keeps information about some
///  compile-time info of a position object.
/// @tparam data__; compile-time information about
///  a position object, stored in binary format:
///  - bit 0: it's white turn to move
///  - bit 1: side to move is in check
///  - bit 2: there is a diagonal based enemy pinner
///  - bit 3: there is a rank/file based enemy pinner

template<uint8_t data__>
class BoardStatus
{
public:
  static constexpr auto has_star_pinner  = bool(data__ & 0b1000);
  static constexpr auto has_cross_pinner = bool(data__ & 0b0100);
  static constexpr auto in_check         = bool(data__ & 0b0010);
  static constexpr auto is_white         = bool(data__ & 0b0001);

  static constexpr auto stm      = is_white ? WHITE      : BLACK;
  static constexpr auto up_right = is_white ? NORTH_EAST : SOUTH_WEST;
  static constexpr auto up_left  = is_white ? NORTH_WEST : SOUTH_EAST;
  static constexpr auto up       = is_white ? NORTH      : SOUTH;
};

/// @brief the constructor for the MoveGenerator class initializes
///  it's members with respect to the given position object.
template<class WhatToDoWithMove>
MoveGenerator<WhatToDoWithMove>::MoveGenerator(const Position& pos)
  : WhatToDoWithMove(pos)
  , brd__(pos)
  , occ__(pos.pieces())
  , friends__(pos.pieces(pos.us()))
  , foes__(pos.pieces(~pos.us()))
  , ep__(pos.ep())
{
  auto stm = pos.us();
  auto ksq = pos.king_sq(stm);

  auto b1 = pseudo_attacks<PAWN  >(ksq, stm)   & pos.pieces(PAWN  , ~stm);
  auto b2 = pseudo_attacks<KNIGHT>(ksq)        & pos.pieces(KNIGHT, ~stm);

  auto b3 = slider_attacks<BISHOP>(ksq, occ__) & pos.pieces(QUEEN , BISHOP, ~stm);
  auto b4 = slider_attacks<ROOK  >(ksq, occ__) & pos.pieces(QUEEN , ROOK  , ~stm);
  auto b5 = xray_attacks  <BISHOP>(ksq, occ__) & pos.pieces(QUEEN , BISHOP, ~stm);
  auto b6 = xray_attacks  <ROOK  >(ksq, occ__) & pos.pieces(QUEEN , ROOK  , ~stm);

  auto b7 = b3 | b4; // slider checkers.

  check_mask__ = b1 | b2 | b7; // all checkers

  double_checked__ = check_mask__.multiple();

  for (auto s : b7) check_mask__ |= between_bb(ksq, s);
  for (auto s : b6) cross_pin__  |= between_bb(ksq, s);
  for (auto s : b5) star_pin__   |= between_bb(ksq, s);

  // move generation starts here!
  generate();
}

/// @brief generate() independently calls the move-generator
///  function for all piece.
/// @tparam Data; holds compile-time information about the
///  chess position under consideration.
/// @note when there is a double check, only the king moves
///  will be generated for that position. so there is no need
///  considering moves of other pieces.
template<class WhatToDoWithMove>
template<uint8_t Data>

#if defined(__GNUC__)
  [[gnu::flatten]]
#endif

void MoveGenerator<WhatToDoWithMove>::generate()
{
  using data = BoardStatus<Data>;

/// KING MOVES MUST ALWAYS BE GENERATED:
{
  Square from = brd__.king_sq(data::stm);

  for (Square to : BitBoard(pseudo_attacks<KING>(from) & ~friends__))
  {
    // for every pseudo-attack of the king, we have to ensure that this
    // destination square is a safe square for our king.
    if (brd__.is_safe(to, data::stm, brd__.pieces() ^ bitbrd(from)))
    {
      WhatToDoWithMove::template push<NORMAL>(from, to);
    }
  }

  // if we are not in check, the generate
  // castling moves if possible.
  if constexpr (!data::in_check)
  {
    // generate queen-side castling move if it is legal.
    if (brd__.can_do_castling(data::stm & QUEEN_SIDE))
    {
      WhatToDoWithMove::template push<CASTLING>(from, from + WEST *2);
    }

    // generate king-side castling move if it is legal.
    if (brd__.can_do_castling(data::stm & KING_SIDE))
    {
      WhatToDoWithMove::template push<CASTLING>(from, from + EAST *2);
    }
  }
}

  // no moves will be generated if our king is double-checked.
  // so there is no need trying to generate at all, otherwise there
  // will be wastage of computation.
  if (double_checked__) return;

/// GENERATE PAWN MOVES:
{
  constexpr auto rank8bb = data::is_white ? bitbrd(RANK_8) : bitbrd(RANK_1);
  constexpr auto rank4bb = data::is_white ? bitbrd(RANK_4) : bitbrd(RANK_5);

  const BitBoard pawns = brd__.pieces(PAWN, data::stm);
  const BitBoard not_pinned = pawns & ~star_pin__ & ~cross_pin__; // pawns not pinned at all
  const BitBoard cross_pinned = pawns & cross_pin__; // pawns pinned horizontally/vertically
  const BitBoard star_pinned = pawns & star_pin__;   // pawns pinned diagonally

  BitBoard b1 = not_pinned.bb<data::up>() & ~occ__;
  BitBoard b2 = not_pinned.bb<data::up_left>() & foes__;
  BitBoard b3 = not_pinned.bb<data::up_right>() & foes__;
  BitBoard b4 = b1.bb<data::up>() & ~occ__ & rank4bb;
  BitBoard b5 = not_pinned.bb<data::up_left>() & ep__;
  BitBoard b6 = not_pinned.bb<data::up_right>() & ep__;

  if (data::has_cross_pinner && cross_pinned)
  {
    b1 |= cross_pinned.bb<data::up>() & cross_pin__ & ~occ__;
    b4 |= b1.bb<data::up>() & ~occ__ & rank4bb;
  }

  if (data::has_star_pinner && star_pinned)
  {
    b2 |= star_pinned.bb<data::up_left>()  & star_pin__ & foes__;
    b3 |= star_pinned.bb<data::up_right>() & star_pin__ & foes__;
    b5 |= star_pinned.bb<data::up_left>()  & star_pin__ & ep__;
    b6 |= star_pinned.bb<data::up_right>() & star_pin__ & ep__;
  }

  // prune the pawn-moves BitBoard with the
  // check-mask BitBoard.
  if constexpr (data::in_check)
  {
    b1 &= check_mask__;
    b2 &= check_mask__;
    b3 &= check_mask__;
    b4 &= check_mask__;
  }

  if (ep__) // there is a legal en-passant capture?
  {
    WhatToDoWithMove::template push<ENPASSANT, data::up_left >(b5);
    WhatToDoWithMove::template push<ENPASSANT, data::up_right>(b6);
  }

  // are there pawns on the the 7TH rank ?
  // generate promotion moves.
  if (rank8bb & (b1 | b2 | b3))
  {
    // compute the 3 different directions
    // for the pawn promotions.
    const auto B1 = b1 & rank8bb;
    const auto B2 = b2 & rank8bb;
    const auto B3 = b3 & rank8bb;

    // remove pawn promotions from
    // normal moves.
    b1 ^= B1, b2 ^= B2, b3 ^= B3;

    // generate promotions.

    WhatToDoWithMove::template push<PROMOTION, data::up      >(B1);
    WhatToDoWithMove::template push<PROMOTION, data::up_left >(B2);
    WhatToDoWithMove::template push<PROMOTION, data::up_right>(B3);
  }

  // generate all moves excluding promotions and en-passant captures.

  WhatToDoWithMove::template push<NORMAL   , data::up      >(b1);
  WhatToDoWithMove::template push<NORMAL   , data::up_left >(b2);
  WhatToDoWithMove::template push<NORMAL   , data::up_right>(b3);
  WhatToDoWithMove::template push<PAWN_JUMP, data::up * 2  >(b4);
}

/// GENERATE KNIGHT MOVES:
{
  // get the BitBoard of all KNIGHTS that are not pinned to the KING.
  for (Square from : BitBoard(brd__.pieces(KNIGHT, data::stm) & ~cross_pin__ & ~star_pin__))
  {
    // get a BitBoard of pseudo-attacks by KNIGHT piece.
    auto pseudo_moves = data::in_check ? pseudo_attacks<KNIGHT>(from) & ~friends__ & check_mask__
                                       : pseudo_attacks<KNIGHT>(from) & ~friends__;

    // generate LEGAL moves.
    WhatToDoWithMove::push(from, pseudo_moves);
  }
}

/// GENERATE BISHOP MOVES:
{
  // get the BitBoard of BISHOPS that are not horizontally/vertically pinned.
  for (Square from : BitBoard(brd__.pieces(BISHOP, data::stm) & ~cross_pin__))
  {
    auto pseudo_moves = data::in_check ? slider_attacks<BISHOP>(from, occ__) & ~friends__ & check_mask__
                                       : slider_attacks<BISHOP>(from, occ__) & ~friends__;

    // bishop can only move along the diagonal in which it is pinned.
    if ( (data::has_star_pinner) && (star_pin__ & bitbrd(from)) )
    {
      pseudo_moves &= pseudo_attacks<BISHOP>(from) & star_pin__;
    }

    // generate LEGAL moves.
    WhatToDoWithMove::push(from, pseudo_moves);
  }
}

/// GENERATE ROOK MOVES:
{
  // get the BitBoard of ROOKS that are not diagonally pinned.
  for (Square from : BitBoard(brd__.pieces(ROOK, data::stm) & ~star_pin__))
  {
    // get a BitBoard of pseudo-attacks by the piece on the square.
    auto pseudo_moves = data::in_check ? slider_attacks<ROOK>(from, occ__) & ~friends__ & check_mask__
                                       : slider_attacks<ROOK>(from, occ__) & ~friends__;

    // rook can only move along the rank/file in which it is pinned.
    if ( (data::has_cross_pinner) && (cross_pin__ & bitbrd(from)) )
    {
      pseudo_moves &= pseudo_attacks<ROOK>(from) & cross_pin__;
    }

    // generate LEGAL moves.
    WhatToDoWithMove::push(from, pseudo_moves);
  }
}

/// GENERATE QUEEN MOVES:
{
  // get the BitBoard of QUEENS.
  for (Square from : BitBoard(brd__.pieces(QUEEN, data::stm)))
  {
    auto pseudo_moves = data::in_check ? slider_attacks<QUEEN>(from, occ__) & ~friends__ & check_mask__
                                       : slider_attacks<QUEEN>(from, occ__) & ~friends__;

    // queen can only move along the diagonal in which it is pinned.
    if (   (data::has_star_pinner)
        && (star_pin__ & bitbrd(from)) )
    {
      pseudo_moves &= pseudo_attacks<BISHOP>(from) & star_pin__;
    }
    // queen can only move along the rank/file in which it is pinned.
    if (   (data::has_cross_pinner)
        && (cross_pin__ & bitbrd(from)) )
    {
      pseudo_moves &= pseudo_attacks<ROOK>(from) & cross_pin__;
    }

    // generate LEGAL moves.
    WhatToDoWithMove::push(from, pseudo_moves);
  }
}

}

// this function calls the appropriate version of generate<>()
// for the position under consideration. there are actually 16 versions
// generate<>(), one for every combination of 1 bit of data which
// represents the following:
// ~ bit 0: is it white's turn to move?
// ~ bit 1: is the side to move in check?
// ~ bit 2: is any friendly piece vertically/horizontally pinned to the king?
// ~ bit 3: is any friendly piece diagonally pinned to the king?
template<class WhatToDoWithMove>
void MoveGenerator<WhatToDoWithMove>::generate()
{
  bool A = brd__.us() == WHITE;
  bool B = check_mask__ != BitBoard::null();
  bool C = cross_pin__ != BitBoard::null();
  bool D = star_pin__ != BitBoard::null();

  A ? B ? C ? D ? generate<0b1111>() :
                  generate<0b0111>() :
              D ? generate<0b1011>() :
                  generate<0b0011>() :
          C ? D ? generate<0b1101>() :
                  generate<0b0101>() :
              D ? generate<0b1001>() :
                  generate<0b0001>() :
      B ? C ? D ? generate<0b1110>() :
                  generate<0b0110>() :
              D ? generate<0b1010>() :
                  generate<0b0010>() :
          C ? D ? generate<0b1100>() :
                  generate<0b0100>() :
              D ? generate<0b1000>() :
                  generate<0b0000>();
}

// Explicit template instantiations!!

template class MoveGenerator<MoveCount>;
template class MoveGenerator<MoveList>;

} // namespace uvn::chess::movegen
