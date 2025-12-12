#include "uvn_chessmovegen/perft.hpp"
#include "uvn_chessmovegen/movecount.hpp"
#include "uvn_chessmovegen/movelist.hpp"
#include "uvn_chessmovegen/movegen.hpp"

namespace uvn::chess {

using namespace movegen;

// the search routine for non-root positions.
template<int Depth> uint64_t qperft(Position&);

/// @brief this function returns the result(node-count)
///  of the perft search at the depth specified by the
///  template parameter.
template<int Depth>
struct Perft
{
  Perft(Position& pos)
  : nodes(qperft<Depth>(pos)) {}
  uint64_t nodes;
};

/// @brief this function returns the result(node count)
///  of the perft search at depth = 1.
template<>
struct Perft<1>
{
  Perft(Position& pos)
    : nodes(MoveGenerator<MoveCount>(pos)()) {}
  uint64_t nodes;
};

/// @brief this is the perft search routine for non-root positions.
///  return the number of position at the leaf of the search-tree
///  with respect to the depth defined by the template parameter.
template<int Depth>
uint64_t qperft(Position& pos)
{
  uint64_t nodes=0;

  for (Move16 m : MoveGenerator<MoveList>(pos))
  {
    MoveInfo mi(pos, m);

    pos.do_move(mi);

    // continue searching. update node-count
    // after the search.
    nodes += Perft<Depth-1>(pos).nodes;

    pos.undo_move(mi);
  }

  return nodes;
}

// our utility for debugging the movegenerator
uint64_t perft(Position& pos, int depth) {

  return depth == 1 ? Perft< 1>(pos).nodes
      :  depth == 2 ? Perft< 2>(pos).nodes
      :  depth == 3 ? Perft< 3>(pos).nodes
      :  depth == 4 ? Perft< 4>(pos).nodes
      :  depth == 5 ? Perft< 5>(pos).nodes
      :  depth == 6 ? Perft< 6>(pos).nodes
      :  depth == 7 ? Perft< 7>(pos).nodes
      :  depth == 8 ? Perft< 8>(pos).nodes
      :  depth == 9 ? Perft< 9>(pos).nodes
                    : Perft<10>(pos).nodes;
}

} // namespace uvn::chess