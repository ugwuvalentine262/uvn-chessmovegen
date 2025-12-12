#include <cmath>
#include <cstring>
#include <random>

#include "uvn_chessmovegen/tables.hpp"
#include "uvn_chessmovegen/position.hpp"

namespace uvn::chess {

// Directions for all knight moves.
constexpr
Direction knight_steps__[] {
  NORTH * 1 + EAST * 2
, SOUTH * 1 + EAST * 2
, NORTH * 1 + WEST * 2
, SOUTH * 1 + WEST * 2
, NORTH * 2 + EAST * 1
, NORTH * 2 + WEST * 1
, SOUTH * 2 + EAST * 1
, SOUTH * 2 + WEST * 1
};

// directions of all king moves
constexpr
Direction king_steps__[] {
  NORTH_EAST, NORTH_WEST
, SOUTH_EAST, SOUTH_WEST
, NORTH     , SOUTH
, EAST      , WEST
};

// directions that can be
// moved by a rook.
constexpr
Direction rook_dirs__[]
{
  NORTH
, SOUTH
, EAST
, WEST
};

// directions that can be moved
// by a bishop.
constexpr
Direction bishop_dirs__[]
{
  NORTH_EAST, NORTH_WEST
, SOUTH_EAST, SOUTH_WEST
};

// magic numbers for bishop.
constexpr
Key bishop_magics__[SQUARE_NB] {

  0x0008201400420220, 0x0891101202504141
, 0x4008180100280408, 0x0c020a0200002851
, 0x2801104001000020, 0x4002226020002022
, 0x0802081402282908, 0x0280420201200200
, 0x0208081050020040, 0x1000204424004040
, 0x0181488220460000, 0x0800020a06040c00
, 0x6040042420080408, 0x0008020904610100
, 0x04410688040221b5, 0x0805008201012000
, 0x4760004002420220, 0x0d88721101010c08
, 0x6004282800202200, 0x4008220104010000
, 0x0030100202105400, 0x418a000020b00801
, 0x0002009048020808, 0x0083000200522240
, 0x2128480020200124, 0x0401044408080802
, 0x001802090c420200, 0x0050480204820040
, 0x2011080401004000, 0x4001020008405000
, 0x0408084422010480, 0x3201004c02021080
, 0x20040260100a2020, 0x0031041108200110
, 0x21140124100a0402, 0x0402040400380210
, 0x0040010100001040, 0x0002007200010082
, 0x0024240c04104110, 0x4102020c21804401
, 0x2102080540040410, 0x2004010808080200
, 0x4102420050020100, 0x0a00602104012040
, 0x0040280101144400, 0x0028009000800410
, 0x2184010204002220, 0x118810c512000242
, 0x0022082202121800, 0x0081041202030510
, 0x000050414c300942, 0x0488200442020002
, 0x4000004108220000, 0x0488080218021210
, 0x0020080210840481, 0x0010010811084098
, 0x0244440048084480, 0x0082020212024210
, 0x4140048047082100, 0x0801000208420200
, 0x1008000038210441, 0x0010102012900240
, 0x100124a0243400a0, 0x0044105001002084

};

// magic numbers for rook.
constexpr
Key rook_magics__[SQUARE_NB] {

  0x2880001040002080, 0x2140200110004004
, 0x42001040200a0080, 0x0100080500100020
, 0x2280068024000800, 0x0a00300802000441
, 0x21001d0000840600, 0x020002204c01018e
, 0x0102002040810204, 0x0141002100400084
, 0x1002004204201080, 0x0002000810204201
, 0x4001000801000412, 0x0122001004080200
, 0x0021000200010004, 0x2001000200804100
, 0x4080144000200041, 0x0101010020804002
, 0x0402020010204080, 0x0a00220010420008
, 0x0055010008001004, 0x2602008004000280
, 0x4010040010010208, 0x0020020000550884
, 0x108a008200204100, 0x0041008100204000
, 0x0070004101002000, 0x0008001010020100
, 0x400a000a00201005, 0x0816000200081005
, 0x0408040101000200, 0x2900188a00290044
, 0x0040004030800081, 0x08a0004010802080
, 0x0103041041002000, 0x0490002101001009
, 0x0008008108800400, 0x05a4000802020010
, 0x000300040b000200, 0x000409ad42000401
, 0x1020448001030021, 0x0020100040004021
, 0x1c50002804002000, 0x0009001000210008
, 0x0100110008010004, 0x0444000201004040
, 0x0840080110040002, 0x024200a049020004
, 0x00a0400834800080, 0x0010002000400440
, 0x0404422001190100, 0x3810000820110100
, 0x1002110108000500, 0x2204000200800480
, 0x0041000402000100, 0x100208a40c410200
, 0x0000104100220882, 0x0001012210854005
, 0x2888401020000901, 0x0000201000050009
, 0x0c41000210080005, 0x0002000408100182
, 0x008430c102100804, 0x0004022410884102

};

/// @brief allocates memory for the magic BitBoard
///  data for a single piece.
Tables::Magic::Magic()
  : mask__(0)
  , magic__(0)
  , attack__((BitBoard*)malloc(4096 * sizeof(BitBoard)))
  , xray__((BitBoard*)malloc(4096 * sizeof(BitBoard)))
  , shift__(0)
{
  memset((void*)attack__, -1, 4096 * sizeof(BitBoard));
  memset((void*)xray__  , -1, 4096 * sizeof(BitBoard));
}

/// @brief destructor deallocates
///  memory allocated during construction.
Tables::Magic::~Magic()
{
  free(attack__);
  free(xray__);
}

/// @brief function evaluates the square resulting from
///  adding the Direction(d) to Square(sq).
bool ok(Square s, Direction d)
{
  return (   okay(s + d)
          && abs(file_of(s) - file_of(s + d)) < 3
          && abs(rank_of(s) - rank_of(s + d)) < 3);
}

/// @brief computes, and returns the occupancy Bitboard.
BitBoard set_occupancy(int index, int n, BitBoard mask)
{
  BitBoard occ = BitBoard::null();

  for (Square s : mask)
  {
    occ |= (index & (1 << --n)) ? bitbrd(s) : BitBoard::null();
  }
  return occ;
}

/// @brief returns a BitBoard of rays, from the given square
///  in the direction specified.
/// @note the square is not included in the rays.
BitBoard ray_bb(Square s, Direction d, BitBoard occ=0)
{
  BitBoard b = BitBoard::null();

  while (ok(s, d) && (bitbrd(s) & occ) == 0)
  {
    s = s + d, b |= bitbrd(s);
  }
  return b;
}

/// @brief initializes the Zobrist tables parameters
///  used for computing, and incrementally updating the
///  key of a chess position.
void Tables::Zobrist::init()
{
  std::mt19937_64 rand_64bit(20250527);

  for (auto& table__ : psq__)
    for (auto& square__ : table__)
        square__ = rand_64bit();

  side_to_move__ = rand_64bit();
  enpassant__ = rand_64bit();

  for (int cr = NO_CASTLING; cr < CASTLING_NB; ++cr)
  {
    castling__[cr] = 0;

    for (Square s : BitBoard(cr))
    {
      Key key = castling__[bitbrd(s)];
      castling__[cr] ^= key ? key : rand_64bit();
    }
  }
}

/// @brief initializes all tables/parameters used by
///  the chess program;
/// - Magic tables
/// - Zobrist parameters
/// - Pseudo-Attack[PieceType] table for every piece
/// - Between-BitBoard[Square][Square] table
/// - Rays-BitBoard[Square][Square] table
void Tables::init()
{
  // initialize pawn attack-table.
  for (Square s = SQ_A1; s <= SQ_H8; ++s)
  {
    pawn_attacks__[WHITE][s] = (bitbrd(s).bb<NORTH>()).east_west();
    pawn_attacks__[BLACK][s] = (bitbrd(s).bb<SOUTH>()).east_west();
  }

  // initialize king attack-table.
  for (Square s = SQ_A1; s <= SQ_H8; ++s)
  {
    for (Direction step : king_steps__)
    {
      pseudo_attacks__[KING][s] |= !ok(s, step) ? BitBoard::null()
                                              : bitbrd(s + step);
    }
  }

  // initialize knight attack-table.
  for (Square s = SQ_A1; s <= SQ_H8; ++s)
  {
    for (Direction step : knight_steps__)
    {
      pseudo_attacks__[KNIGHT][s] |= !ok(s, step) ? BitBoard::null()
                                                : bitbrd(s + step);
    }
  }

  // initialize attacks and magic BitBoard for sliding pieces.
  for (Square s = SQ_A1; s <= SQ_H8; ++s)
  {
    bishop_magic__[s].init(s, bishop_magics__[s], bishop_dirs__);
    rook_magic__[s].init(s, rook_magics__[s], rook_dirs__);

    pseudo_attacks__[QUEEN][s] = pseudo_attacks__[BISHOP][s] = slider_attacks<BISHOP>(s, 0);
    pseudo_attacks__[QUEEN][s] |= pseudo_attacks__[ROOK][s] = slider_attacks<ROOK>(s, 0);
  }

  // initializes the between-BB, and line-BB tables.
  for (Square s = SQ_A1; s <= SQ_H8; ++s) {
    for (Square q = SQ_A1; q <= SQ_H8; ++q) {
      for (Direction d : king_steps__)
      {
        if ((ray_bb(s, d) & bitbrd(q)) != BitBoard::null())
        {
          between_bb__[s][q] = (ray_bb(s, d) & ray_bb(q, -d)) | bitbrd(q);
          line_bb__[s][q] = (ray_bb(s, d) | ray_bb(q, -d));
        }
      }
    }
  }
  Zobrist::init();
}

/// @brief computes the magic info parameters of the piece-type
///  defined by the template parameter, with respect to the
///  specified square.
void Tables::Magic::init(Square sq, Key magic, const Direction dir[])
{
  BitBoard edge = ((bitbrd(RANK_1) | bitbrd(RANK_8)) & ~bitbrd(rank_of(sq)))
                | ((bitbrd(FILE_A) | bitbrd(FILE_H)) & ~bitbrd(file_of(sq)));

  BitBoard occ[4096], atk[4096], pin[4096];

  for (auto n = 0; n < 4; ++n)
  {
    mask__ |= ray_bb(sq, dir[n]) & ~edge;
  }

  shift__ = SQUARE_NB - mask__.count();
  magic__ = magic;

  for (auto index = 0; index < (1 << mask__.count()); index++)
  {
    occ[index] = set_occupancy(index, mask__.count(), mask__);
    atk[index] = pin[index] = BitBoard::null();

    for (auto n = 0; n < 4; n++)
    {
      BitBoard ray = ray_bb(sq, dir[n], occ[index]);

      atk[index] |= ray;
      pin[index] |= (ray & occ[index]) ? ray_bb(sq, dir[n], occ[index] & ~ray)
                                       : BitBoard::null();
    }
  }
  for (auto index = 0; index < (1 << mask__.count()); index++)
  {
    unsigned magic_id = (occ[index] * magic__) >> shift__;

    if (attack__[magic_id] == ~BitBoard::null())
    {
      attack__[magic_id] = atk[index];
      xray__[magic_id] = pin[index];
    }
  }
}

/// @brief function computes the zobrist-key of the
///  specified position object.
Key compute_key(const Position& pos)
{
  Key k = 0;

  for (Square s : pos.pieces())
  {
    k ^= psqt_key(pos.piece_on(s), s);
  }

  k ^= castling_key(~pos.castle_rights() & 0xf);

  k ^= pos.us() != BLACK ? 0 : color_key();

  k ^= pos.ep() ? 0 : enpassant_key();

  return k;
}

} // namespace uvn::chess
