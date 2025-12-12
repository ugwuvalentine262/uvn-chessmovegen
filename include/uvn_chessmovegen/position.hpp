#pragma once

#include "tables.hpp"
#include "types.hpp"

namespace uvn::chess {

/// THE STATE-INFO HOLDS IMPORTANT INFORMATION ABOUT
/// A CHESS POSITION THAT ARE COSTLY TO UPDATE WHEN RETRACTING
/// A MOVE FROM THE POSITION; THEY ARE RATHER COPIED.
struct StateInfo
{
  // the key of the position object immediately after
  // this move was applied.
  Key key__ = 0;

  // en-passant square(if any).
  BitBoard ep__ = 0;

  // a 32-bit unsigned integer that stores information
  // about the castling rights of the position.
  int castle_rights__ = 0;

  // the side that made this move.
  Color side__;
};

class MoveInfo;

/// THE POSITION CLASS STORES INFORMATION REGARDING THE
/// BOARD REPRESENTATION SUCH AS THE PIECES, SIDE-TO-MOVE,
/// HASH-KEY, CASTLING-RIGHTS INFO, ...
struct Position
{
  friend class MoveInfo;
private:

  // BitBoards of the paths traveled by the king during the castling
  // move, for each casting type.
  BitBoard castle_path__[CASTLING_NB];

  // contains BitBoards for all the possible pieces on the board.
  BitBoard piece_bb__[PIECE_NB];

  // contains the BitBoard of pieces for both color.
  BitBoard color_bb__[COLOR_NB];

  // contains some important numbers for updating our castling right
  // keys while making a move to the position. it is used for detecting
  // loss of castling rights while making moves.
  int castle_mask__[SQUARE_NB] {};

  // contains the pieces occupied be each square of
  // the chess board.
  Piece mail_box__[SQUARE_NB] {};

  // StateInfo stores relevant information about
  // the position that are costly to update during
  // undo-move(). they are rather copied.
  StateInfo si__;

public:

  /// @brief returns a BitBoard of pieces of the
  /// specified type.
  BitBoard pieces(PieceType pt) const
  {
    return piece_bb__[pt | 8]
         | piece_bb__[pt];
  }

  /// @brief returns a BitBoard of 2 pieces of the specified types.
  BitBoard pieces(PieceType p1, PieceType p2) const
  {
    return pieces(p1) | pieces(p2);
  }

  /// @brief returns a BitBoard of all the
  /// pieces on the chess board.
  BitBoard pieces() const
  {
    return color_bb__[WHITE] | color_bb__[BLACK];
  }

  /// @brief gets a BitBoard of the specified PieceType and Color.
  BitBoard pieces(PieceType pt, Color c) const
  {
    return piece_bb__[pt & c];
  }

  /// @brief returns a BitBoard of the pieces of the specified
  /// types wrt to the specified color.
  BitBoard pieces(PieceType p1, PieceType p2, Color c) const
  {
    return piece_bb__[p1 & c] | piece_bb__[p2 & c];
  }

  /// @brief gets a BitBoard of pieces
  /// of the specified color.
  BitBoard pieces(Color c) const
  {
    return color_bb__[c];
  }

  /// @brief gets a BitBoard representation
  /// of the en-passant square.
  BitBoard ep() const
  {
    return si__.ep__;
  }

  /// @brief checks whether or not we still have the
  /// specified castling right(s).
  bool has_right(CastlingRights cr) const
  {
    return (si__.castle_rights__ & cr) == cr;
  }

  /// @brief we are eligible to castle if all the following conditions are met:
  /// ~ we still have right to do the casting move
  /// ~ there are no pieces on the casting path
  /// ~ the castling path is not attacked by enemy pieces
  /// @param cr; just a single castling right. ie only one
  /// bit of this variable must be set.
  /// @note 'king in check' is not handled by this function.
  bool can_do_castling(CastlingRights cr) const
  {
    // TODO: ensure that one bit is set.
    auto king_path = castle_path__[cr] & ~0x0202020202020202ull;

    return  has_right(cr)
         && !(pieces() & castle_path__[cr])
         && is_safe((*king_path), us(), pieces())
         && is_safe((*++king_path), us(), pieces());
  }

  /// @brief returns true if the king of the
  /// given color is in check.
  bool in_check(Color c) const
  {
    return !is_safe(king_sq(c), c, pieces());
  }

  /// @brief returns true if the side to move is in check.
  bool in_check() const
  {
    return in_check(us());
  }

  /// @brief returns true if there is no piece
  ///  on Square(s)
  bool empty(Square s) const
  {
    return mail_box__[s] == NULL_PIECE;
  }

  /// @brief returns true if the given square is not attacked by pieces,
  /// opposite to that of the specified color.
  bool is_safe(Square s, Color c, BitBoard occ) const
  {
    return !(pieces(BISHOP, QUEEN, ~c) & slider_attacks<BISHOP>(s, occ))
        && !(pieces(ROOK,   QUEEN, ~c) & slider_attacks<ROOK  >(s, occ))
        && !(pieces(KNIGHT       , ~c) & pseudo_attacks<KNIGHT>(s))
        && !(pieces(PAWN         , ~c) & pseudo_attacks<PAWN  >(s, c))
        && !(pieces(KING         , ~c) & pseudo_attacks<KING  >(s));
  }

private:

  /// @brief moves the specified Piece(pc) from the given origin
  /// Square(from) to the destination Square(to).
  /// @note this operation assumes that the specified Piece(pc)
  /// is the piece at the origin square.
  void move_piece(Piece pc, Square from, Square to)
  {
    auto from_to = bitbrd(from) | bitbrd(to);

    piece_bb__[pc] ^= from_to;
    color_bb__[color_of(pc)] ^=  from_to;
    mail_box__[from] = NULL_PIECE;
    mail_box__[to] = pc;
  }

  /// @brief puts the given Piece(pc) on the specified
  /// specified Square(sq).
  /// @note this operation assumes that the specified
  /// square is empty.
  void put_piece(Piece pc, Square sq)
  {
    if (!pc) return;

    color_bb__[color_of(pc)] |= bitbrd(sq);
    piece_bb__[pc] |= bitbrd(sq);
    mail_box__[sq] = pc;
  }

  /// @brief removes the given piece from the
  /// specified Square(s).
  void remove_piece(Piece pc, Square sq)
  {
    if (!pc) return;

    color_bb__[color_of(pc)] &= ~bitbrd(sq);
    piece_bb__[pc] &= ~bitbrd(sq);
    mail_box__[sq] = NULL_PIECE;
  }

  /// @brief verifies that the en-passant square is a valid, one
  /// with respect to the color making the en-passant capture move.
  /// @note this test assumes that the previous/next move is a pawn push.
  bool verify_ep(Square EP, Color c) const
  {
    BitBoard b1 = bitbrd(EP + ~c);
    BitBoard b2 = bitbrd(EP + c);

    BitBoard b3 = b1.east_west() & pieces(PAWN, c);

    if (!b3) return false;

    Square ksq = king_sq(c);
    BitBoard b4 = pieces() & ~(b1 | b2 | bitbrd(*b3));
    BitBoard b5 = bitbrd(rank_of(ksq)) & slider_attacks<ROOK>(ksq, b4);

    return (b5 & pieces(ROOK, QUEEN, ~c)) == BitBoard::null();
  }

public:

  /// @brief gets the piece on the specified square.
  Piece piece_on(Square s) const
  {
    return mail_box__[s];
  }


  /// @brief gets the square of the king of
  ///  the specified Color(c).
  Square king_sq(Color c) const
  {
    return *piece_bb__[KING & c];
  }

  /// @brief gets the castling rights configuration
  ///  of the position. this is an integer where all
  ///  the castling bits of all available castling
  ///  rights of the position are set.
  int castle_rights() const
  {
    return si__.castle_rights__;
  }

  /// @brief gets the color of the side to move.
  Color us() const
  {
    return si__.side__;
  }

  /// @brief gets the key of the current position.
  ///  the zobrist-key is updated incrementally whenever
  ///  a move is make to the position.
  Key key() const
  {
    return si__.key__;
  }

  /// @brief function draws the position object to the specified
  /// output stream, and also writes other information such as the
  /// the FEN notation of the position, as well as the
  /// key of the position.
  std::ostream& format(std::ostream&) const;

  /// @brief gets the std::string representation of the
  ///  Forsyth-Edwards Notation (FEN) of the position.
  std::string fen() const;

  /// @brief verifies that the position is a valid one.
  /// @return TRUE iff the position is a valid chess position.
  ///  FALSE otherwise.
  bool verify() const;

  /// @brief retracts the move defined by the given MoveInfo
  ///  object from the position. after this operation, the position
  ///  will be EXACTLY as it was before the move was made.
  void undo_move(MoveInfo&);

  /// @brief function applies the specified move to the
  ///  position. the key of the position, and other parameters
  ///  are updated to reflect this move.
  void do_move(MoveInfo&);

  /// @brief sets the castling specified castling right of
  /// the position object.
  /// @note only one castling right MUST be set at a time.
  /// therefore CastlingRights(cr) MUST have one bit set.
  void set_castling(CastlingRights);

  /// @brief constructor initializes the position object with
  /// the Forsyth-Edwards Notation(FEN) representation of a
  /// chess position.
  Position(std::string, bool&);

  /// the position object must always
  /// be initialized.
  Position()= delete;
};

/// THIS CLASS STORES INFORMATION NEEDED TO RESTORE
/// A POSITION OBJECT TO IT'S PREVIOUS STATE WHEN WE
/// RETRACT A MOVE.
struct MoveInfo
{

public:

  const StateInfo si__;

  const bool is_normal__;
  const bool is_enpassant__;
  const bool is_promotion__;
  const bool is_castling__;
  const bool is_pawnjump__;

  const Square from__;
  const Square to__;
  const Square capt_sq__;

  const Piece capt__;
  const Piece piece__;
  const Piece final_pc__;

public:

  // castling-move specific methods. should not be called
  // for non-castling moves.
  Square rook_to() const { return file_of(to__) == FILE_G ? from__ + EAST : from__ + WEST; }
  Square rook_from() const { return file_of(to__) != FILE_G ? to__ + WEST * 2 : to__ + EAST; }
  Piece castle_rook() const { return ROOK & si__.side__; }

  /// constructor initializes the object with the
  /// given position object, and the move.
  MoveInfo(Position& pos, Move16 m)
    : si__(pos.si__)
    , is_normal__((0xf000 & m) == NORMAL)
    , is_enpassant__((0xf000 & m) == ENPASSANT)
    , is_promotion__((0xf000 & m & PROMOTION))
    , is_castling__((0xf000 & m) == CASTLING)
    , is_pawnjump__((0xf000 & m) == PAWN_JUMP)
    , from__(from(m))
    , to__(to(m))
    , capt_sq__(is_enpassant__ ? to__ + ~si__.side__ : to__)
    , capt__(pos.piece_on(capt_sq__))
    , piece__(pos.piece_on(from__))
    , final_pc__(is_promotion__ ? PieceType(m>>13) & si__.side__ : piece__)
  {}
};

} // namespace uvn::chess
