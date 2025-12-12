#pragma once

#include "types.hpp"

namespace uvn::chess {
namespace Tables {

/// THIS CLASS HOLDS ALL MAGIC BITBOARDS
/// RELEVANT DATA FOR A SINGLE SQUARE.
class Magic
{
  // a BitBoard of the pseudo-attacks of the slider wrt to the
  // square under consideration. this BitBoard excludes squares
  // at the edges of the board.
  BitBoard mask__;

  // a magic number used for mapping every possible occupancy to
  // an index that looks up it's corresponding attack.
  Key magic__;

  // an database of all possible attacks
  // on a single square.
  BitBoard *attack__;

  // an database of all possible
  // xray attacks from a single square.
  BitBoard *xray__;

  // signed integer which is used together with a BitBoard(mask__),
  // to map a given occupancy BitBoard to it's corresponding index
  // in the attack tables.
  int shift__;

public:

  /// @brief returns the corresponding attack of the specified
  ///  occupancy BitBoard.
  BitBoard attack(BitBoard occ) const
  {
    return attack__[(occ & mask__) * magic__ >> shift__];
  }

  /// @brief returns the corresponding xray attack of the
  ///  the specified occupancy BitBoard.
  BitBoard xray(BitBoard occ) const
  {
    return xray__[(occ & mask__) * magic__ >> shift__];
  }

  // computes all rook and bishop attacks at startup. magic BitBoards
  // are used to look up attacks of sliding pieces. as a reference see
  // www.chessprogramming.org/Magic_Bitboards.
  void init(Square, Key, const Direction[]);

  // destructor deallocates memory.
  ~Magic();

  // constructor.
  Magic();
};

// a table containing pseudo-attacks for pawn pieces of both colours.
inline BitBoard pawn_attacks__[COLOR_NB][SQUARE_NB];

// this table contains a BitBoard of the rays connecting 2 different
// squares. if the 2 squares are otherwise not aligned, then the BitBoard
// will be empty.
inline BitBoard between_bb__[SQUARE_NB][SQUARE_NB];

// this is a table containing BitBoards, representing an entire line
// which intersect the 2 squares used to index the table. this BitBoard
// is otherwise empty if the 2 squares are not aligned.
inline BitBoard line_bb__[SQUARE_NB][SQUARE_NB];

// contains pseudo-attacks for all pieces excluding pawns. because the
// colour of the pawn is considered while generating pawn moves, which is not
// true for all other piece-types.
inline BitBoard pseudo_attacks__[PIECE_TYPE_NB][SQUARE_NB];

// bishop and rook magic BitBoard relevant data
// for every square.
inline Magic bishop_magic__[SQUARE_NB];
inline Magic rook_magic__[SQUARE_NB];

namespace Zobrist {

// en-passant key should always be flagged to the position key whenever
// there is an available en-passant square. this key must also be un-flagged
// after the loss of the making a move preceding the pawn move that created
// the en-passant square in the first place.
inline Key enpassant__;

// this key should be flagged whenever there is a loss
// of castling right for any side.
inline Key castling__[CASTLING_NB];

// this key key should be flagged whenever a piece moves
// of the board, or a piece is captured.
inline Key psq__[PIECE_NB][SQUARE_NB];

// this is always flagged to the position key whenever a
// move is made, which indicates the side to move.
inline Key side_to_move__;

// initializes the zobrist table. this is a table containing
// keys for every possible piece on every possible square of the board.
// it also has keys for en-passant, castling, as well key for the side to move.
// this table is very essential for computing the key of any possible
// chess position.
void init();

} // namespace uvn::cmg::Tables::Zobrist

// this function is used to initialize various look-up
// tables. must be called at program start-up.
void init();

} // namespace uvn::cmg::Tables

class Position;

// computes, and returns the key of the position.
Key compute_key(const Position&);

/// @brief returns the pseudo-attacks BitBoard of the piece-type
///  given by the template-parameter, with respect to the specified
///  square, and colour of the piece(relevant for pawn attacks).
/// @tparam pt; the piece-type under consideration.
/// @param sq; the square of the piece.
/// @param c; the color of the piece. the parameter is
///  only relevant for pawn pieces, since the color of the
///  pawn determines the direction of the attack.
template<PieceType pt>
inline BitBoard pseudo_attacks(Square sq, Color c=WHITE)
{
  return pt != PAWN ? Tables::pseudo_attacks__[pt][sq]
                    : Tables::pawn_attacks__[c][sq];
}

/// @brief returns the legal attacks BitBoard of the given
///  piece-type with respect to the Square(sq) of the piece,
///  and the occupancy BitBoard.
/// @tparam pt; the type of piece for which the attack is
///  to be generated. only slider pieces will be evaluated.
/// @param s; the square of the piece to be evaluated.
/// @param occ; the occupancy BitBoard.
/// @note the attacks of the queen piece is a combination
///  of the rook and bishop attacks for that particular square.
template<PieceType pt>
inline BitBoard slider_attacks(Square s, BitBoard occ)
{
  static_assert(   pt == BISHOP
                || pt == QUEEN
                || pt == ROOK
  , "ATTACKS CAN ONLY BE COMUTED FOR SLIDING PIECES");

  return pt == BISHOP ? Tables::bishop_magic__[s].attack(occ)
       : pt == ROOK   ? Tables::rook_magic__[s].attack(occ)
                      : Tables::bishop_magic__[s].attack(occ)
                      | Tables::rook_magic__[s].attack(occ);
}

/// @brief computes the xray attacks from the given square,
///  with respect to the specified occupancy BitBoard.
template<PieceType pt>
inline BitBoard xray_attacks(Square s, BitBoard occ)
{
  static_assert(   pt == BISHOP
                || pt == ROOK
  , "XRAY-ATTACKS CAN ONLY BE COMUTED FOR ROOKS AND BISHOPS");

  return pt == BISHOP ? Tables::bishop_magic__[s].xray(occ)
                      : Tables::rook_magic__[s].xray(occ);
}

/// @brief returns a BitBoard of squares between 2 different
///  squares if they are aligned. this BitBoard includes
///  Square(s2) and excludes Square(s1). an empty BitBoard is
///  returned if the squares are not aligned.
inline BitBoard between_bb(Square s1, Square s2)
{
  return Tables::between_bb__[s1][s2];
}

/// @brief returns a BitBoard representing an entire line (from board edge
///  to board edge) that intersects the two given squares. if the given squares
///  are not on a same column/row/diagonal, the function returns 0. for instance,
///  line_bb(SQ_C4, SQ_F7) will return a BitBoard with the A2-G8 diagonal.
inline BitBoard line_bb(Square s1, Square s2)
{
  return Tables::line_bb__[s1][s2];
}

/// @brief this function returns the Zobrist key of
/// the specified piece, on the given square.
inline Key psqt_key(Piece pc, Square sq)
{
  return Tables::Zobrist::psq__[pc][sq];
}

/// @brief returns the Zobrist en-passant key.
inline Key enpassant_key()
{
  return Tables::Zobrist::enpassant__;
}

/// @brief returns the Zobrist equivalence
///  of making a move(changing of sides).
inline Key color_key()
{
  return Tables::Zobrist::side_to_move__;
}

/// @brief returns the castling key with respect to
/// the specified castling rights.
inline Key castling_key(int cr)
{
  return Tables::Zobrist::castling__[cr];
}

} // namespace uvn::chess
