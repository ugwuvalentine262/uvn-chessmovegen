# UVN-CHESSMOVEGEN 

  Copyright (c) 2025 Ugwu Valentine Nna-Nnaya. All rights reserved.

  This project is licensed under the **MIT License**. See LICENSE.txt file for more details.

## Overview

  UVN-CHESSMOVEGEN is a very fast chess move generator library implemented in C++, 
  for efficient generation of legal moves with minimal latency. This was implemented using 
  BitBoards (uint64_t) with a lot of bitwise operations, which made it a lot faster than mailbox 
  representations. Magic BitBoards were also used for move generation. Even though magic Bitboards 
  are inherently cache-unaware, they are still signigicantly better than other methods.

  Chess move generators are not so difficulty to implement, and also not easy to 
  optimize, and are also difficult to debug. You can easily use this library in your chess
  program for move generation, thereby saving a whole lot of work.

## Building

  ```bash
  # Check out the library.
  $ git clone https://github.com/google/uvn-chessmovegen.git
  # Go to the library root directory
  $ cd uvn-chessmovegen
  # Make a build directory to place the build output.
  $ cmake -E make_directory "build"
  # Generate build system files with cmake.
  $ cmake -S . -B build -DUVN_CHESSMOVEGEN_BUILD_BENCHMARK=ON -DCMAKE_BUILD_TYPE=Release
  # Generate targets 
  $ cmake --build build --config Release
  ```

## Example 

  ```c++
  #include <cassert>

  #include "uvn_chessmovegen.hpp"

  using namespace uvn::chess::movegen;
  using namespace uvn::chess;

  int main() 
  {
    // tables MUST be initialized at program startup.
    Tables::init(); 

    bool okay=true;
    Position pos("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - -", okay);

    assert(okay);

    // generate all legal moves and store in an array.
    // iterator support.
    MoveGenerator<MoveList> mlist(pos); 

    // count legal moves only. faster mlist.
    MoveGenerator<MoveCount> mcount(pos);

    std::cout << "The number of legal moves (mcount): " << mcount() << std::endl;
    std::cout << "The number of legal moves (mlist): " << mlist.size() << std::endl;

    for (Move16 m : mlist) 
    {
      // move-info contains all information about the 
      // move and position information necessary for undoing 
      // the move. see include/uvn_cmg/position.hpp

      MoveInfo mi(pos, m);

      pos.do_move(mi);

      std::cout << move(m) << std::endl;

      pos.undo_move(mi);
    }
  }
  ```

## Results

  The perft results of the move generator alone is not enough to tell us how fast or how
  slow the move generator is. Due to this limitation, I decided to compare it with the perft
  results of stockfish chess engine, and qperft by H.G Muller (on a single thread).

  I ran the perft search with depth=6 from the chess starting position, and these were
  the results that I got on my CPU.

  ![](images/start_compare.png)

  I then decided to run the search again with depth=6 on the Kiwipete position.
  These were the result on my CPU.

  ![](images/kiwi_compare.png)

  The results showed that showed that uvn-chessmovegen searced around 300M nps,
  which is approximately 120% speed gain compared to stockfish's 137M nps, and 80%
  speed gain compared to qperft's 169M nps.

## Running Benchmark

  ```bash
  # run perft search with depth=6 on start position
  benchmark 6 --start

  # runs built-in benchmark, default-depth=5
  benchmark

  # run perft search with depth=4 on the 3 specified positions
  benchmark 4 --kiwi --start "6k1/6p1/6Pp/ppp5/3pn2P/1P3K2/1PP2P2/3N4 b - -"
  ```
