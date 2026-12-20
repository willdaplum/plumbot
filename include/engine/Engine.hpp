#pragma once

#include <atomic>
#include <mutex>
#include <optional>
#include <string>

#include "chess.hpp"
#include "engine/Command.hpp"

class PositionEvaluation {
public:
  PositionEvaluation();

  PositionEvaluation(double score);

  PositionEvaluation(double score, int moves_to_mate);

  PositionEvaluation(double score, int moves_to_mate, chess::Move move);

  double score;
  int moves_to_mate;
  chess::Move move;
};

class Engine {
public:
  Engine();

  Engine(std::ostream& os);

  /**
   * @brief Sets debug flag
   * DebugOption::ON -> deterministic moves
   * DebugOption::OFF -> randomize choice of move (of equal value)
   * @param debug_mode Flag to be set
   */
  void set_debug(DebugOption debug_mode);

  /**
   * @brief Get debug flag
   * @return DebugOption::ON or DebugOption::OFF
   */
  DebugOption get_debug();

  /**
   * @brief Sets board to given fen position
   * @param fen valid fen string https://en.wikipedia.org/wiki/Forsyth%E2%80%93Edwards_Notation
   */
  void set_position(std::string fen);

  /**
   * @brief Sets board fen to standard starting position
   * "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"
   */
  void set_position_new_game();

  /**
   * @brief Interprets UCI commands and forwards to chess engine
   * @return fen of the board https://en.wikipedia.org/wiki/Forsyth%E2%80%93Edwards_Notation
   */
  std::string get_position();

  chess::Board get_board();

  /**
   * @brief Make move on engine board
   * @param uci_move move in UCI format
   */
  void push_move_uci(std::string uci_move);

  void send_id();

  void send_info(std::string info);

  void send_uciok();

  void send_isready();

  void send_search_info(PositionEvaluation best_move, int ply);

  chess::Move get_best_move();

  /**
   * @brief Choose move on board using minimax with alphabeta
   * @param go_params UCI accepted parameters on how to execute search
   * @return Move on memeber board engine finds to be optimal
   */
  chess::Move find_move(GoParameters go_params);

  /**
   * @brief Compare two PositionEvaluation objects, with a choice to maximize or minimize.
   * Evaluations ranked as follows:
   * 1) Prefer Move to null move
   * 2) Has mate > no mate > opponent has mate
   * 3) Prefer less moves to mate (or more if opponent mate inevitable)
   * 4) Score
   * @param a evaluation to be considered
   * @param b evaluation to be considered
   * @param maximizing_player true if maximizing the choices, false if minimizing
   * @return true if a is better, false if b is better
   */
  bool compare_moves(PositionEvaluation a, PositionEvaluation b, bool maximizing_player);

  /**
   * @brief Immediately end searching from find_move function, which will return
   * best already searched move
   */
  void stop_search();

  /**
   * @brief Sets maximum thinking time for engine for human playability
   *        or testing purposes. Does not override infinite.
   * @param think_time_ms maximum think time in milliseconds
   */
  void set_max_think_time(int think_time_ms);

private:
  PositionEvaluation minimax(int depth, double alpha, double beta, bool maximizing_player,
                             bool is_root);

  PositionEvaluation static_evaluation();

  int get_piece_value(chess::PieceType piece_type);

  void set_stop_time();

  bool out_of_time();

  std::ostream& m_os = std::cout;
  const std::string m_id_name = "plumbot";
  const std::string m_id_author = "will cooley";
  GoParameters m_go_params = GoParameters();

  DebugOption m_debug_mode = DebugOption::OFF;
  std::atomic_bool m_stop_search = false;

  std::mutex m_best_move_mutex;
  chess::Move m_best_move = chess::Move::NO_MOVE;

  std::mutex m_board_mutex;
  chess::Board m_board = chess::Board(chess::constants::STARTPOS);

  std::optional<std::chrono::time_point<std::chrono::steady_clock>> m_stop_time;

  std::mutex m_max_think_time_mutex;
  std::chrono::duration<double> m_max_think_time = std::chrono::milliseconds(45000);

  std::unordered_map<int, int> m_piece_values = {{static_cast<int>(chess::PieceType::PAWN), 1},
                                                 {static_cast<int>(chess::PieceType::BISHOP), 3},
                                                 {static_cast<int>(chess::PieceType::KNIGHT), 3},
                                                 {static_cast<int>(chess::PieceType::ROOK), 5},
                                                 {static_cast<int>(chess::PieceType::QUEEN), 9},
                                                 {static_cast<int>(chess::PieceType::NONE), 0},
                                                 {static_cast<int>(chess::PieceType::KING), 0}};
};