#pragma once

#include <string>
#include <cassert>
#include <sstream>
#include <cstdint>

#if defined(_MSC_VER)
  #include <intrin.h> // Microsoft header for _BitScanForward64()
#endif

namespace uvn::chess {

typedef uint64_t Key;

/// A move just needs 16 bits to be formally represented:
/// ~ bit  0- 5: destination square (from 0 to 63)
/// ~ bit  6-11: origin square (from 0 to 63)
/// ~ bit    12: promotion
/// ~ bit    13: en-passant
/// ~ bit    14: castling
/// ~ bit    15: pawn-jump
///
/// whenever the promotion bit is set, the last 3 bit-fields
/// is used to encode the type of the promotion piece.
enum Move16 : uint16_t {};

/// the castling rights configuration of any chess
/// chess position can be represented with at most
/// four(4) bits of information.
/// ~ bit 0: WHITE  king-castling right
/// ~ bit 1: WHITE queen-castling right
/// ~ bit 2: BLACK  king-castling right
/// ~ bit 3: BLACK queen-castling right
constexpr auto CASTLING_NB =16;
enum CastlingRights : int {

  NO_CASTLING
, WHITE_OO
, WHITE_OOO = WHITE_OO << 1
, BLACK_OO  = WHITE_OO << 2
, BLACK_OOO = WHITE_OO << 3

, KING_SIDE      = WHITE_OO  | BLACK_OO
, QUEEN_SIDE     = WHITE_OOO | BLACK_OOO
, WHITE_CASTLING = WHITE_OO  | WHITE_OOO
, BLACK_CASTLING = BLACK_OO  | BLACK_OOO

};

constexpr auto COLOR_NB =2;
enum Color :
  int32_t { WHITE , BLACK };

enum Direction : int32_t {

  NORTH =  8
, EAST  =  1
, SOUTH = -8
, WEST  = -1
, NORTH_EAST =  9
, NORTH_WEST =  7
, SOUTH_WEST = -9
, SOUTH_EAST = -7
};

enum MoveType : uint16_t {

  NORMAL
, PROMOTION  = (1 << 12)
, ENPASSANT  = (1 << 13)
, CASTLING   = (1 << 14)
, PAWN_JUMP  = (1 << 15)
};

constexpr auto PIECE_TYPE_NB = 7;
enum PieceType : uint8_t {

  NULL_PIECE_TYPE
, PAWN
, KNIGHT
, BISHOP
, ROOK
, QUEEN
, KING
};

constexpr auto PIECE_NB = 15;
enum Piece : uint8_t {

  NULL_PIECE
, W_PAWN
, W_KNIGHT
, W_BISHOP
, W_ROOK
, W_QUEEN
, W_KING
, B_PAWN = 9
, B_KNIGHT
, B_BISHOP
, B_ROOK
, B_QUEEN
, B_KING
};

constexpr auto RANK_NB=8;
enum Rank : int8_t  {

  RANK_1=0
, RANK_4=3
, RANK_5=4
, RANK_6=5
, RANK_7=6
, RANK_8=7
};

constexpr auto FILE_NB=8;
enum File :
  int8_t { FILE_A, FILE_G=6, FILE_H };

constexpr auto SQUARE_NB = 64;
enum Square : uint8_t {
  SQ_A1 =0, SQ_A8 =56
, SQ_E1 =4, SQ_E8 =60
, SQ_H1 =7, SQ_H8 =63

};

/// THIS IS A HANDY CLASS WHICH FACILITATES THE MANIPULATION OF BITBOARDS.
/// THIS CLASS ACTUALLY STORES A SINGLE 64-BIT UNSIGNED INTEGER. AND SINCE A
/// CHESS BOARD IS MADE UP OF 64 UNIQUE SQUARES, IT MAKES SENSE TO REPRESENT THE
/// PIECES AS A SET OF BITBOARDS. THIS FORM OF REPRESENTATION MAKES THE
/// MANIPULATION OF PIECES ON THE CHESS BOARD VERY SIMPLE.
class BitBoard
{

public:
  static constexpr auto FILE_Abb = 0x0101010101010101ull;
  static constexpr auto FILE_Hbb = 0x8080808080808080ull;

private:
  // a BitBoard is represented by
  // a 64-bit unsigned integer.
  uint64_t bb__;

public:

  /// @brief gets the number of bits in the
  /// BitBoard that are set.
  uint32_t count() const
  {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_popcountll(bb__);
#elif defined(_MSC_VER)
    return __popcnt64(bb__);
#else
    int x=0;
    for (int i=0;i<64;i++)
      x += !!(bb__&(1ull<<i));
    return x;
#endif
  }

  /// @brief returns true if and only if there is more
  /// than 1 bit of the BitBoard is set.
  bool multiple() const
  {
    return bb__ & (bb__ - 1);
  }

  /// @brief this static member function returns a
  /// BitBoard where all bits are set to zero.
  static constexpr BitBoard null()
  {
    return BitBoard(0);
  }

  /// @brief shifts the BitBoard to the right by N
  /// number of bits.
  /// @param N; the number of bits to be shifted.
  /// @return the resulting BitBoard object.
  constexpr BitBoard operator>>=(const uint32_t N)
  {
    return bb__ >>= N;
  }

  /// @brief shifts the BitBoard to the lest by N
  /// number of bits.
  /// @param N; the number of bits to be shifted.
  /// @return the resulting BitBoard object.
  constexpr BitBoard operator<<=(const uint32_t N)
  {
    return bb__ <<= N;
  }

  /// @brief the 1's complement operator reverses
  /// all the bits of the BitBoard.
  constexpr BitBoard operator ~() const
  {
    return ~bb__;
  }

  /// @brief the right-shift operator returns a
  /// BitBoard that has been shifted to the right
  /// by N number of bits.
  /// @param N; the number of bits to shift the BitBoard.
  constexpr BitBoard operator>>(const uint32_t N) const
  {
    return bb__ >> N;
  }

  /// @brief the left-shift operator returns a
  /// BitBoard that has been shifted to the left
  /// by N number of bits.
  /// @param N; the number of bits to shift the BitBoard.
  constexpr BitBoard operator<<(const uint32_t N) const
  {
    return bb__ << N;
  }

  /// @brief returns a BitBoard object formed by xor-ing
  /// *this BitBoard with the specified BitBoard.
  /// @param bb; the operand. a 64-bit unsigned integer.
  constexpr BitBoard operator^(const uint64_t bb) const
  {
    return bb__ ^ bb;
  }

  /// @brief performs the bitwise (^) operation on the BitBoard
  /// with respect to the specified BitBoard(operand).
  /// @param bb; the operand. a 64-bit unsigned integer.
  /// @return the resulting BitBoard object.
  constexpr BitBoard operator^= (const uint64_t bb)
  {
    return bb__ ^= bb;
  }

  /// @brief returns a BitBoard object formed by performing
  /// a bitwise (&) operation with the specified BitBoard.
  /// @param bb; the operand. a 64-bit unsigned integer.
  constexpr BitBoard operator& (const uint64_t bb) const
  {
    return bb__ & bb;
  }

  /// @brief performs the bitwise (&) operation on the BitBoard
  /// with respect to the specified BitBoard(operand).
  /// @param bb; the operand. a 64-bit unsigned integer.
  /// @return the resulting BitBoard object.
  constexpr BitBoard operator&=(const uint64_t bb)
  {
    return bb__ &= bb;
  }

  /// @brief returns a BitBoard object formed by performing
  /// a bitwise (|) operation with the specified BitBoard.
  /// @param bb; the operand. a 64-bit unsigned integer.
  constexpr BitBoard operator|(const uint64_t bb) const
  {
    return bb__ | bb;
  }

  /// @brief performs the bitwise (|) operation on the BitBoard
  /// with respect to the specified BitBoard(operand).
  /// @param bb; the operand. a 64-bit unsigned integer.
  /// @return the resulting BitBoard object.
  constexpr BitBoard operator|= (const BitBoard bb)
  {
    return bb__ |= bb;
  }

  /// @brief our custom type-cast converts the object
  /// a 64-bit unsigned integer.
  constexpr operator uint64_t () const
  {
    return bb__;
  }

  /// @brief returns a version of the BitBoard that
  /// has been shifted to the left and right.
  BitBoard east_west() const
  {
    return ((bb__ << 1) & ~FILE_Abb)
         | ((bb__ >> 1) & ~FILE_Hbb);
  }

  /// @brief returns a version of the BitBoard that has
  /// been shifted to the direction defined by the
  /// template parameter.
  template<Direction dir>
  constexpr BitBoard bb() const
  {
    return  dir == NORTH      ?  bb__              << 8
          : dir == SOUTH      ?  bb__              >> 8
          : dir == EAST       ? (bb__ & ~FILE_Hbb) << 1
          : dir == WEST       ? (bb__ & ~FILE_Abb) >> 1
          : dir == NORTH_EAST ? (bb__ & ~FILE_Hbb) << 9
          : dir == SOUTH_WEST ? (bb__ & ~FILE_Abb) >> 9
          : dir == NORTH_WEST ? (bb__ & ~FILE_Abb) << 7
          : dir == SOUTH_EAST ? (bb__ & ~FILE_Hbb) >> 7
          : 0;
  }

  /// @brief gets a version of the BitBoard that has been
  /// shifted to the direction given by the template parameter,
  /// with respect to the specified occupancy BitBoard removed.
  template<Direction dir>
  constexpr BitBoard bb(const BitBoard occ) const
  {
    return bb<dir>() & ~occ;
  }

  // support for range based iterators.

  BitBoard begin() const { return *this; }
  BitBoard end() const { return null(); }

  /// @brief operator pops the least-significant-bit
  /// (lsb) of the BitBoard.
  BitBoard& operator++()
  {
    bb__ &= bb__ - 1;
    return *this;
  }

  /// @brief comparison operator returns true if this BitBoard
  /// does not equal the specified BitBoard.
  bool operator!=(BitBoard bb) const
  {
    return bb__ != bb;
  }

  /// @brief gets the square of the least-significant-bit(lsb)
  /// in the non-zero BitBoard.
  /// @brief the behavior of this function is undefined
  /// whenever the BitBoard is empty.
  Square operator* () const
  {
#if defined(__GNUC__) || defined(__clang__)
    return (Square)__builtin_ctzll(bb__);
#elif defined(_MSC_VER)
    uint32_t idx;
    _BitScanForward64(&idx, bb__);
    return (Square) idx;
#else
    uint32_t idx;
    for (; idx<64; idx++)
      if ((1ull<<idx)&bb__) return (Square) idx;
    return (Square)idx;
#endif // defined
  }

  /// @brief constructor initializes the object
  /// with the specified 64-bit unsigned integer.
  constexpr
  BitBoard(const uint64_t bb)
    : bb__(bb)
  {}

  /// @brief the default constructor.
  /// nothing will be initialized in this case.
  BitBoard() =default;
};

} // namespace uvn::chess

// overloaded operator returns the castling right configuration of
// the given color with respect to the specified castling right.
constexpr uvn::chess::CastlingRights operator&(uvn::chess::Color c, uvn::chess::CastlingRights cr)
{
  return uvn::chess::CastlingRights((c == uvn::chess::WHITE ? uvn::chess::WHITE_CASTLING : uvn::chess::BLACK_CASTLING) & cr);
}

// overloaded operator returns the addition of the given directions.
constexpr uvn::chess::Direction operator+(uvn::chess::Direction d1, uvn::chess::Direction d2)
{
  return uvn::chess::Direction(int(d1) + int(d2));
}

// returns the multiplication of the given direction
// by the specified integer.
constexpr uvn::chess::Direction operator*(uvn::chess::Direction d, int i)
{
  return uvn::chess::Direction(int(d) * i);
}

// overloaded operator returns the negation of the given directions.
constexpr uvn::chess::Direction operator-(uvn::chess::Direction d)
{
  return uvn::chess::Direction(-int(d));
}

// overloaded operator returns a color which is the reverse
// or opposite of the specified color.
constexpr uvn::chess::Color operator~(uvn::chess::Color c)
{
  return uvn::chess::Color(c ^ uvn::chess::BLACK);
}

// overloaded operator returns a pieces, formed by merging the given
// piece-type with the specified color.
constexpr uvn::chess::Piece operator&(uvn::chess::PieceType pt, uvn::chess::Color c)
{
  return uvn::chess::Piece((c << 3) | pt);
}

// an overloaded increment operator increases the
// specified Rank to the next level.
// note that this operation does not test for the
// the validity of the resulting Rank.
inline uvn::chess::Rank operator++(uvn::chess::Rank& r)
{
  return r = uvn::chess::Rank(int8_t(r) + 1);
}

// an overloaded decrement operator reduces the specified
// Rank to the next level(previous).
// note that this operation does not test for the
// the validity of the resulting Rank.
inline uvn::chess::Rank operator--(uvn::chess::Rank& r)
{
  return r = uvn::chess::Rank(int8_t(r) - 1);
}

// an overloaded increment operator increases the
// specified File to the next (upper) level.
// note that this operation does not test for the
// the validity of the resulting File.
inline uvn::chess::File operator++(uvn::chess::File& f)
{
  return f = uvn::chess::File(int8_t(f) + 1);
}

// an overloaded decrement operator reduces the specified
// File to the next (lower) level.
// note that this operation does not test for the
// the validity of the resulting File.
inline uvn::chess::File operator--(uvn::chess::File& f)
{
  return f = uvn::chess::File(int8_t(f) - 1);
}

// the 1's complement operator of a square
// returns a square with the same file, but an opposite
// Rank to that of the given square.
constexpr uvn::chess::Square operator~(uvn::chess::Square s)
{
  return uvn::chess::Square(s ^ 56);
}

// this operator returns the given square, relative
// to the specified color. ie, if the color is white, it
// returns the square unchanged, otherwise it returns
// the flipped version of the square. see operator~(Square).
constexpr uvn::chess::Square operator&(uvn::chess::Square s, uvn::chess::Color c)
{
  return c ^ uvn::chess::BLACK ? s : ~s;
}

// returns the square at the location of Direction d
// from Square s.
constexpr uvn::chess::Square operator+(uvn::chess::Square s, uvn::chess::Direction d)
{
  return uvn::chess::Square(int(s) + d);
}

// returns the square at the opposite location of
// Direction d, from Square s.
constexpr uvn::chess::Square operator-(uvn::chess::Square s, uvn::chess::Direction d)
{
  return uvn::chess::Square(int(s) - d);
}

// operator returns the square to the north of the given
// square if the color is white, otherwise it returns
// the square to the south.
constexpr uvn::chess::Square operator+(uvn::chess::Square s, uvn::chess::Color c)
{
  return s + (c ^ uvn::chess::BLACK ? uvn::chess::NORTH : uvn::chess::SOUTH);
}

// increment operator increases the
// specified Square to the next level.
// note that this operation does not test for the
// the validity of the resulting Square.
inline uvn::chess::Square operator++(uvn::chess::Square& s)
{
  return s = uvn::chess::Square(int(s) + 1);
}

namespace uvn::chess {

/// @return the type of the specified piece.
constexpr PieceType type_of(Piece pc)
{
  return PieceType(pc & 0b111);
}

/// @brief returns a BitBoard representation of
/// the given rank.
/// @note this operation does not test for the
/// validity of the Rank being evaluated. this
/// job is left to the user of the function.
constexpr BitBoard bitbrd(Rank r)
{
  return 0xffull << (r * 8);
}

/// @brief this function tests whether the rank is
///  a valid rank of the chess board.
/// @return true if the rank is valid, otherwise false.
constexpr bool okay(Rank r)
{
  return r <= RANK_8 && r >= RANK_1;
}

/// @brief function returns a BitBoard representation
/// of the specified File.
/// @note this operation does not test for the
/// validity of the File being evaluated. this
/// job is left to the user of the function.
constexpr BitBoard bitbrd(File f)
{
  return BitBoard::FILE_Abb << f;
}

/// @brief this function tests whether the rank is
///  a valid File of the chess board.
/// @return true if the rank is valid, otherwise false.
constexpr bool okay(File f)
{
  return f <= FILE_H && f >= FILE_A;
}

/// @brief this function returns the rank of the given
/// square relative to the given colour which defaults
/// to white.
constexpr Rank rank_of(Square s, Color c =WHITE)
{
  return Rank((s & c) >> 3);
}

/// @brief this function returns the file of the
/// given square.
constexpr File file_of(Square s)
{
  return File(s & 7);
}

/// @brief returns the BitBoard representation of
/// the given square.
/// @note this operation does not test for the
/// validity of the Square being evaluated. this
/// job is left to the user of the function.
constexpr BitBoard bitbrd(Square s)
{
  return BitBoard(1ull << s);
}

/// @brief this function tests whether the rank is
/// a valid Square of the chess board.
/// @return true if the rank is valid, otherwise false.
constexpr bool okay(Square s)
{
  return s <= SQ_H8 && s >= SQ_A1;
}

/// @brief returns a square formed by merging the
/// specified file, and rank.
constexpr Square square(File f, Rank r)
{
  return Square((r << 3) + f);
}

/// @brief returns the colour of the specified piece.
constexpr Color color_of(Piece pc)
{
  return pc & 8 ? BLACK : WHITE;
}

/// @brief returns the origin square of the
/// given move.
constexpr Square from(Move16 m)
{
  return Square((m >> 6) & 0x3f);
}

/// @brief returns the destination square
/// of the given move.
constexpr Square to(Move16 m)
{
  return Square(m & 0x3f);
}

/// @brief converts a Square to a string in algebraic notation (g1, a7, etc.)
inline std::string square(Square s)
{
  return { char('a' + file_of(s)), char('1' + rank_of(s)) };
}

/// @brief converts a Move16 to a string in coordinate notation (g1f3, a7a8q).
inline std::string move(Move16 m)
{
  std::string name = square(from(m)) + square(to(m));

  if ((uint16_t(m) & uint16_t(PROMOTION))!=0) // promotion move?
  {
    name += "  nbrq "[m>>13];
  }
  return name;
}

/// @brief reads an object of type T from the
/// specified input-stream.
template<class T>
inline T yield(std::stringstream& ss)
{
  T value; ss >> value;
  return value;
}

} // namespace uvn::chess
