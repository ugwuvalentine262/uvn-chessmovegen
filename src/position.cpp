#include "uvn_chessmovegen/position.hpp"

namespace uvn::chess {

// a list of all possible chess pieces.
const Piece all_pieces__[] =
{             NULL_PIECE, W_PAWN, W_KNIGHT, W_BISHOP, W_ROOK, W_QUEEN, W_KING,
  NULL_PIECE, NULL_PIECE, B_PAWN, B_KNIGHT, B_BISHOP, B_ROOK, B_QUEEN, B_KING
};

// a char representation of all chess pieces.
const std::string piece_to_icon__ = ".PNBRQK..pnbrqk";

// the string representation of all possible
// castling right configurations.
const std::string castle_rights__[]
{
  "-", "K", "Q", "KQ", "k", "Kk"
, "Qk", "KQk", "q", "Kq", "Qq", "KQq"
, "kq", "Kkq", "Qkq", "KQkq"
};

// constructor initializes the position object with
// the Forsyth-Edwards Notation(FEN) representation of a
// chess position.
Position::Position(std::string FEN, bool& ok)
  : castle_path__ {}, piece_bb__ {}, color_bb__ {}
{
  char ch, col, row;
  std::stringstream ss(FEN);

  ss >> std::noskipws;

  for (Square sq = SQ_A8; (ss >> ch) && !isspace(ch); )
  {
    uint64_t idx = 0;

    if (isdigit(ch)) sq = sq + Direction(ch - '0');

    else if (ch  ==  '/')
    {
      sq = sq + SOUTH * 2;
      ok = ok && (file_of(sq) == FILE_A);
    }

    else if ((idx = piece_to_icon__.find(ch)) != std::string::npos)
    {
      put_piece(all_pieces__[idx], sq), sq = sq + EAST;
    }
  }

  char c = tolower(yield<char>(ss));
  si__.side__ = (c != 'b') ? WHITE : BLACK;

  ok = (ok)
    && (in_check(~us()) == 0);

  yield<char>(ss);

  while ((ss >> ch) && !isspace(ch))
  {
    if (ch == 'K') set_castling(WHITE_OO);
    if (ch == 'Q') set_castling(WHITE_OOO);
    if (ch == 'k') set_castling(BLACK_OO);
    if (ch == 'q') set_castling(BLACK_OOO);
  }

  if ((ss >> col) && isalpha(col) && (ss >> row) && isdigit(row))
  {
    Square EP = square(File(col - 'a'), Rank((row - '1')));

    ok = (ok)
      && (empty(EP))
      && (empty(EP + us()))
      && (rank_of(EP, us()) == RANK_6)
      && (piece_on(EP + ~us()) == (PAWN & ~us()));

    // set en-passant square iff the capture is possible.
    // i.e., if capturing the pawn will result in own-check
    // by a horizontal sliding piece.
    if (verify_ep(EP, us()))
    {
      si__.ep__ = bitbrd(EP);

      // detect a special case of illegal positions where capturing the pawn will
      // result in own-check by a diagonal sliding enemy piece.

      Square ksq = king_sq(us()); // our king's square

      // get diagonal x-ray to king's square by enemy sliders.
      BitBoard b1 = xray_attacks<BISHOP>(ksq, pieces()) & pieces(QUEEN , BISHOP, ~us());

      // a BitBoard containing the square of the pawn
      // to be captured.
      BitBoard b2 = bitbrd(EP + ~us());

      for (Square s : b1)
        if (BitBoard::null() != (between_bb(ksq, s) & b2))
        {
          si__.ep__ = BitBoard::null(); // disable en-passant
        }
    }
  }

  si__.key__ = compute_key(*this);
  ok = ok && verify();
}

// this member function draws the position object to the specified
// output stream, and also writes other information such as the
// the FEN notation of the position, as well as the
// key of the position.
std::ostream& Position::format(std::ostream& os) const
{
  os << "  +-----------------+ \n";

  for (Rank r = RANK_8; r >= RANK_1; --r)
  {
    os << r + 1 << " | ";

    for (File f = FILE_A; f <= FILE_H; ++f)
    {
      os << piece_to_icon__[piece_on(square(f, r))] << " ";
    }

    os << "|\n";
  }
  os << "  +-----------------+     \n"
     << "    A B C D E F G H\n\nFEN: "

     << fen() << "\n\n";

  return os;
}

// sets the castling specified castling right of
// the position object. note that only one castling right
// MUST be set at a time. therefore CastlingRights(cr) MUST
// have one bit set.
void Position::set_castling(CastlingRights cr)
{
  assert(BitBoard(cr).count() ==1 && "ONE CASTLING RIGHT MUST BE SET AT A TIME");

  Square king_sq = (cr & 3) ? SQ_E1 : SQ_E8;
  Direction dir = (cr & 5) ? EAST : WEST;
  Square rook_sq = king_sq + dir * (dir != WEST ? 3 : 4);

  si__.castle_rights__ |= cr;
  castle_path__[cr] = between_bb(king_sq, rook_sq) & ~bitbrd(rook_sq);
  castle_mask__[rook_sq] = cr;
  castle_mask__[king_sq] |= castle_mask__[rook_sq];
}

// gets the std::string representation of the
// Forsyth-Edwards Notation (FEN) of the position.
std::string Position::fen() const
{
  std::ostringstream oss;

  for (Rank r = RANK_8; r >= RANK_1; --r)
  {
    for (File f = FILE_A; f <= FILE_H; ++f)
    {
      auto empty_cnt = 0;

      while (okay(f) && empty(square(f, r)))
      {
        ++empty_cnt, ++f;
      }

      if (empty_cnt) oss << empty_cnt;
      if (okay(f)) oss << piece_to_icon__[piece_on(square(f, r))];
    }
    oss << (r ? "/" : "");
  }

  oss << (~us() ? " w " : " b ")
      << castle_rights__[castle_rights()]
      << " "
      << (ep() ? square(*ep()) : "-");

  return oss.str();
}

// performs some position consistency checks to ensure
// that the chess position is a legal one.
bool Position::verify() const
{
  // white still has king-castle right, in an invalid position?
  if (    has_right(WHITE_OO)
      && (piece_on(SQ_E1) != W_KING ||  piece_on(SQ_H1) != W_ROOK))
  {
    return 0;
  }

  // white still has queen-castle right, in an invalid position?
  if (    has_right(WHITE_OOO)
      && (piece_on(SQ_E1) != W_KING ||  piece_on(SQ_A1) != W_ROOK))
  {
    return 0;
  }

  // black still has king-castle right, in an invalid position?
  if (    has_right(BLACK_OO)
      && (piece_on(SQ_E8) != B_KING ||  piece_on(SQ_H8) != B_ROOK))
  {
    return 0;
  }

  // black still has queen-castle right, in an invalid position?
  if (    has_right(BLACK_OOO)
      && (piece_on(SQ_E8) != B_KING ||  piece_on(SQ_A8) != B_ROOK))
  {
    return 0;
  }

  // pawns cannot be on the 1st/8th rank.
  if (   (bitbrd(RANK_1) & pieces(PAWN))
      || (bitbrd(RANK_8) & pieces(PAWN)))
  {
    return 0;
  }

  // each side must have only one king.
  if (   pieces(KING, WHITE).count() != 1
      || pieces(KING, WHITE).count() != 1)
  {
    return 0;
  }

  // each side must have a maximum of 16 pieces.
  if (   pieces(WHITE).count() > 16
      || pieces(BLACK).count() > 16)
  {
    return 0;
  }

  // at this point, the position is a
  // valid chess position. therefore return TRUE.
  return 1;
}

// this member function applies the specified move to the
// position. the key of the position, and other parameters
// are updated to reflect this move.
void Position::do_move(MoveInfo& mi)
{
  if (mi.capt__) // capture?
  {
    remove_piece(mi.capt__, mi.capt_sq__);
    si__.key__ ^= psqt_key(mi.capt__, mi.capt_sq__);
  }

  if (si__.ep__) // unflag en-passant key
  {
    si__.key__ ^= enpassant_key();
    si__.ep__ = BitBoard::null();
  }

  // an integer containing castling rights that were lost as a result of this move.
  auto castling_loss =
    (castle_mask__[mi.from__]  | castle_mask__[mi.to__]) &  si__.castle_rights__;

  // if there is a loss of castling right(s),
  // update the key of the position.
  if (castling_loss)
  {
    si__.key__ ^= castling_key(castling_loss);
    si__.castle_rights__ ^= castling_loss;
  }

  if (mi.is_enpassant__ || mi.is_normal__)
  ;

  else if(mi.is_pawnjump__)
  {
    if (verify_ep(mi.from__ + us(), ~us()))
    {
      si__.ep__ = bitbrd(mi.from__ + us());
      si__.key__ ^= enpassant_key();
    }
  }

  else if (mi.is_castling__)
  {
    move_piece(mi.castle_rook(), mi.rook_from(), mi.rook_to());

    si__.key__ ^= psqt_key(mi.castle_rook(), mi.rook_from())
               ^  psqt_key(mi.castle_rook(), mi.rook_to());
  }

  else if (mi.is_promotion__)
  {
    remove_piece(mi.piece__, mi.from__);
    put_piece(mi.final_pc__, mi.from__);

    si__.key__ ^= psqt_key(mi.final_pc__, mi.from__)
               ^  psqt_key(mi.piece__, mi.from__);
  }

  move_piece(mi.final_pc__, mi.from__, mi.to__);

  si__.key__ ^= color_key()
             ^  psqt_key(mi.final_pc__, mi.from__)
             ^  psqt_key(mi.final_pc__, mi.to__);

  si__.side__ = ~si__.side__;
}

// member function retracts the move defined by the given MoveInfo
// object from the position. after this operation, the position
// will be EXACTLY as it was before the move was made.
void Position::undo_move(MoveInfo& mi)
{
  if (mi.is_normal__ || mi.is_pawnjump__ || mi.is_enpassant__)
  ;

  else if (mi.is_castling__)
  {
    move_piece(mi.castle_rook(), mi.rook_to(), mi.rook_from());
  }

  else if (mi.is_promotion__)
  {
    remove_piece(mi.final_pc__, mi.to__);
    put_piece(mi.piece__, mi.to__);
  }

  move_piece(mi.piece__, mi.to__, mi.from__);
  put_piece(mi.capt__, mi.capt_sq__);

  si__ = mi.si__; // update state-info.
}

} // namespace uvn::chess
