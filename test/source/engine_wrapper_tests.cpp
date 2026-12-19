#include <gtest/gtest.h>

#include <chrono>
#include <future>
#include <thread>

#include "engine/EngineInterface.hpp"

// TODO: engine wrapper setup, teardown, set debug on
class EngineWrapperTest : public ::testing::Test {
protected:
  std::ostringstream oss;
  EngineInterface engine_interface = EngineInterface(oss);  // expensive object

  void SetUp() override {
    engine_interface.process_command("debug on");
    oss.str("");
    oss.clear();
  }

  void TearDown() override { engine_interface.process_command("position startpos"); }
};

TEST_F(EngineWrapperTest, DebugCommand) {
  engine_interface.process_command("debug on");
  std::string info = oss.str();
  EXPECT_TRUE(info == "info debug mode on\n");
  oss.str("");

  engine_interface.process_command("debug off");
  info = oss.str();
  EXPECT_TRUE(info == "");
  oss.str("");

  engine_interface.process_command("debug on");
  info = oss.str();
  EXPECT_TRUE(info == "info debug mode on\n");
  oss.str("");

  oss.clear();
}

TEST_F(EngineWrapperTest, PositionCommand) {
  oss.str("");
  engine_interface.process_command("position startpos");
  std::string info = oss.str();
  EXPECT_TRUE(info == "info fen rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1\n");
  oss.str("");

  engine_interface.process_command("position startpos moves a2a3 f7f6");
  info = oss.str();
  info = info.substr(info.rfind("info fen"));
  EXPECT_TRUE(info == "info fen rnbqkbnr/ppppp1pp/5p2/8/8/P7/1PPPPPPP/RNBQKBNR w KQkq - 0 2\n");
  oss.str("");

  engine_interface.process_command(
      "position fen r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3");
  info = oss.str();
  EXPECT_TRUE(info
              == "info fen r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3\n");
  oss.str("");
  oss.clear();
}

// fen: 2R5/2p2kp1/5p1p/r1p2N2/p7/2P5/bP3PPP/2K2R2 b - - 9 29
TEST_F(EngineWrapperTest, TwoMoveRepetitionNotNull) {
  /* engine_interface.process_command(
      "position startpos moves d2d4 b7b6 e2e4 b8c6 f1b5 a7a6 b5c6 d7c6 c1g5 h7h6 g5h4 g8f6 h4f6 "
      "e7f6 c2c3 a8a7 b1d2 d8e7 d1f3 c6c5 d4c5 b6c5 g1e2 f6f5 e4f5 e7d7 h1f1 a6a5 d2c4 f7f6 f3h5 "
      "e8e7 e2f4 d7f5 f4g6 e7d8 h5f5 c8f5 g6h8 f5e6 c4e3 d8e8 e1c1 a5a4 h8g6 e6a2 g6f8 e8f8 e3f5 "
      "a7a5 d1d8 f8f7 d8c8 a5a7 c8d8 a7a5 d8c8");*/
  engine_interface.process_command("setoption name execution value sequential");
  engine_interface.process_command(
      "position fen 2R5/2p2kp1/5p1p/r1p2N2/p7/2P5/bP3PPP/2K2R2 b - - 9 29");

  std::string info = oss.str();
  EXPECT_TRUE(info == "info fen 2R5/2p2kp1/5p1p/r1p2N2/p7/2P5/bP3PPP/2K2R2 b - - 9 29\n");
  oss.str("");

  engine_interface.process_command("go");
  std::string bestmove = oss.str();
  auto bestmove_index = bestmove.rfind("bestmove");
  if (bestmove_index != std::string::npos) {
    bestmove = bestmove.substr(bestmove.rfind("bestmove"));
  }

  EXPECT_TRUE(bestmove != "" && bestmove != "bestmove a1a1\n" && bestmove != "bestmove a1a1");
  oss.str("");
  oss.clear();
}

TEST_F(EngineWrapperTest, GoInfiniteAndStop) {
  engine_interface.process_command("setoption name execution value concurrent");
  engine_interface.process_command("position fen k7/8/8/8/1Q6/2Q5/8/3K4 w - - 0 1");

  oss.str("");
  engine_interface.process_command("go infinite");
  std::this_thread::sleep_for(std::chrono::milliseconds(1000));

  std::string bestmove = oss.str();
  auto bestmove_index = bestmove.rfind("bestmove");
  EXPECT_TRUE(bestmove_index == std::string::npos);

  engine_interface.process_command("stop");
  std::this_thread::sleep_for(std::chrono::milliseconds(100));

  bestmove = oss.str();
  bestmove_index = bestmove.rfind("bestmove");
  if (bestmove_index != std::string::npos) {
    bestmove = bestmove.substr(bestmove.rfind("bestmove"));
  }
  EXPECT_TRUE(bestmove != "");
  oss.str("");
  oss.clear();
}

TEST_F(EngineWrapperTest, GoSearchMoves) {
  engine_interface.process_command("setoption name execution value sequential");
  engine_interface.process_command("position fen k6r/8/1Q6/1Q6/1Q6/1Q6/1QPPPP2/1Q1K4 w - - 0 1");

  oss.str("");
  engine_interface.process_command("go searchmoves c2c3 c2c4 d2d3 d2d4 b1a1");
  std::string bestmove = oss.str();
  auto bestmove_index = bestmove.rfind("bestmove");
  if (bestmove_index != std::string::npos) {
    bestmove = bestmove.substr(bestmove.rfind("bestmove"));
  }
  EXPECT_TRUE(bestmove == "bestmove b1a1\n");

  oss.str("");
  engine_interface.process_command("go searchmoves e2e3");
  bestmove = oss.str();
  bestmove_index = bestmove.rfind("bestmove");
  if (bestmove_index != std::string::npos) {
    bestmove = bestmove.substr(bestmove.rfind("bestmove"));
  }
  EXPECT_TRUE(bestmove == "bestmove e2e3\n");

  oss.str("");
  oss.clear();
}

TEST_F(EngineWrapperTest, GoNodes) {
  engine_interface.process_command("setoption name execution value sequential");
  engine_interface.process_command("position fen k7/5p2/1KN5/5p2/8/4N3/8/8 w - - 0 1");

  oss.str("");
  engine_interface.process_command("go nodes 77");

  std::string bestmove = oss.str();
  auto bestmove_index = bestmove.rfind("bestmove");
  if (bestmove_index != std::string::npos) {
    bestmove = bestmove.substr(bestmove.rfind("bestmove"));
  }
  EXPECT_TRUE(bestmove == "bestmove e3f5\n");

  oss.str("");
  oss.clear();
}

TEST_F(EngineWrapperTest, GoTime) {
  engine_interface.process_command("setoption name execution value sequential");

  // white to move
  engine_interface.process_command("position startpos");
  auto start = std::chrono::steady_clock::now();
  engine_interface.process_command("go wtime 100 btime 100 winc 0 binc 0");
  auto finish = std::chrono::steady_clock::now();
  std::chrono::duration<double> diff = finish - start;
  EXPECT_TRUE(diff <= std::chrono::milliseconds(4));  // Should exe. in 3.33ms

  // black to move
  engine_interface.process_command("position startpos a2a3");
  start = std::chrono::steady_clock::now();
  engine_interface.process_command("go wtime 100 btime 100 winc 0 binc 0");
  finish = std::chrono::steady_clock::now();
  diff = finish - start;
  EXPECT_TRUE(diff <= std::chrono::milliseconds(4));  // Should exe. in 3.33ms

  // increment
  engine_interface.process_command("position startpos");
  start = std::chrono::steady_clock::now();
  engine_interface.process_command("go wtime 100 btime 100 winc 6 binc 6");
  finish = std::chrono::steady_clock::now();
  diff = finish - start;
  EXPECT_TRUE(diff <= std::chrono::milliseconds(10));  // Should exe. in 9.33ms

  // movetime
  engine_interface.process_command("position startpos");
  start = std::chrono::steady_clock::now();
  engine_interface.process_command("go movetime 2");
  finish = std::chrono::steady_clock::now();
  diff = finish - start;
  EXPECT_TRUE(diff <= std::chrono::milliseconds(3));  // Should exe. in 2ms

  // max think time
  engine_interface.process_command("position startpos");
  engine_interface.process_command("setoption name maxthink value 2");
  start = std::chrono::steady_clock::now();
  engine_interface.process_command("go");
  finish = std::chrono::steady_clock::now();
  diff = finish - start;
  EXPECT_TRUE(diff <= std::chrono::milliseconds(3));  // Should exe. in 2ms

  oss.str("");
  oss.clear();
}  // TODO: also increase default depth by a ton if we're making move time
   //       limit engine, and change regular engine tests appropriately

TEST_F(EngineWrapperTest, GameBeginning) {
  engine_interface.process_command("setoption name execution value concurrent");
  engine_interface.process_command("uci");
  engine_interface.process_command("isready");

  std::string moves = "";
  for(size_t i = 0; i < 5; ++i) {
    std::string position_command = "position startpos";
    if(moves != "") {
      position_command += " moves " + moves;
    }
    engine_interface.process_command(position_command);
    // engine_interface.process_command("go");
    engine_interface.process_command("go wtime 100 btime 100 winc 0 binc 0");
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    
    std::string bestmove = oss.str();
    auto bestmove_index = bestmove.rfind("bestmove");
    if (bestmove_index != std::string::npos) {
      bestmove = bestmove.substr(bestmove.rfind("bestmove"));
    }
    EXPECT_TRUE(bestmove != "" && bestmove != "bestmove a1a1\n");
    oss.str("");
    if(moves != "") {
      moves += " ";
    }
    moves += bestmove.substr(bestmove.find(' ') + 1, 4);
  }
}