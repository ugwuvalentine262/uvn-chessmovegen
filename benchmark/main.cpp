#include <chrono>
#include <iostream>
#include <string>
#include <vector>

#include "uvn_chessmovegen.hpp"

using namespace uvn::chess;
using namespace movegen;

using BenchmarkSuite = std::vector<std::string>;

const std::string kiwipete = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -";
const std::string startpos = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -";

const BenchmarkSuite defaultBM = {
  startpos
, kiwipete
, "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - -"
, "4rrk1/pp1n3p/3q2pQ/2p1pb2/2PP4/2P3N1/P2B2PP/4RRK1 b - -"
, "rq3rk1/ppp2ppp/1bnpb3/3N2B1/3NP3/7P/PPPQ1PP1/2KR3R w - -"
, "r1bq1r1k/1pp1n1pp/1p1p4/4p2Q/4Pp2/1BNP4/PPP2PPP/3R1RK1 w - -"
, "r3r1k1/2p2ppp/p1p1bn2/8/1q2P3/2NPQN2/PPP3PP/R4RK1 b - -"
, "r1bbk1nr/pp3p1p/2n5/1N4p1/2Np1B2/8/PPP2PPP/2KR1B1R w kq -"
, "r1bq1rk1/ppp1nppp/4n3/3p3Q/3P4/1BP1B3/PP1N2PP/R4RK1 w - -"
, "4r1k1/r1q2ppp/ppp2n2/4P3/5Rb1/1N1BQ3/PPP3PP/R5K1 w - -"
, "2rqkb1r/ppp2p2/2npb1p1/1N1Nn2p/2P1PP2/8/PP2B1PP/R1BQK2R b KQ -"
, "r1bq1r1k/b1p1npp1/p2p3p/1p6/3PP3/1B2NN2/PP3PPP/R2Q1RK1 w - -"
, "3r1rk1/p5pp/bpp1pp2/8/q1PP1P2/b3P3/P2NQRPP/1R2B1K1 b - -"
, "r1q2rk1/2p1bppp/2Pp4/p6b/Q1PNp3/4B3/PP1R1PPP/2K4R w - -"
, "4k2r/1pb2ppp/1p2p3/1R1p4/3P4/2r1PN2/P4PPP/1R4K1 b - -"
, "3q2k1/pb3p1p/4pbp1/2r5/PpN2N2/1P2P2P/5PP1/Q2R2K1 b - -"
, "6k1/6p1/6Pp/ppp5/3pn2P/1P3K2/1PP2P2/3N4 b - -"
, "3b4/5kp1/1p1p1p1p/pP1PpP1P/P1P1P3/3KN3/8/8 w - -"

};

/// @brief returns the current time-point expressed
///  in milliseconds.
uint64_t now_ms()
{
  return std::chrono::duration_cast<std::chrono::milliseconds>
        (std::chrono::steady_clock::now().time_since_epoch()).count();
}

int main(int argc, char *argv[])
{
  Tables::init();

  std::cout << " Usage: <Depth=5> [\"FEN-STRING\"| --start | --kiwi].\n"
            << "\tSpecifying only the depth runs the built-in benchmarks.\n"
            << "\tYou can specify as many positions as you want.\n\n";

  BenchmarkSuite benchmarks;

  int depth = 5;

  if (argc > 1) {
    try { depth = std::stoi(argv[1]); }
    catch (const std::exception&) {}
  }

  if (argc <= 2) {
    benchmarks = defaultBM;
  }

  for (auto idx=2; idx < argc; idx++) {

    const std::string pos = argv[idx];

    benchmarks
      .emplace_back(pos=="--kiwi" ? kiwipete 
                  : pos=="--start"? startpos
                                  : pos);
  }

  for (const auto& benchmark : benchmarks) {

    auto ok = true;
    Position pos(benchmark, ok);

    if (!ok) // Bad FEN?
    {
      std::cout << "Bad FEN: " << benchmark << std::endl << std::endl;
      continue;
    }

    pos.format(std::cout);

    auto start = now_ms();
    auto nodes = perft(pos, depth);
    auto elapsed = now_ms() - start + 1;
    auto nps = int(nodes / (elapsed / 1e3));

    std::cout 
    
      << "depth = " 
      << depth
      << std::endl
      << "nodes = " 
      << nodes 
      << std::endl
      << "time  = " 
      << elapsed 
      << " ms" 
      << std::endl
      << "speed = " 
      << nps 
      << " nps" 
      << std::endl
      << "============================================\n"
      << std::endl;
  }
}
