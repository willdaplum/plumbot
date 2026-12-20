#include "engine/Engine.hpp"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <limits>
#include <mutex>
#include <optional>
#include <random>
#include <thread>

#include "engine/Command.hpp"

namespace {
  // excludes king & none, as they don't have a defined value
  constexpr chess::PieceType valued_piece_types[]
      = {chess::PieceType::PAWN, chess::PieceType::BISHOP, chess::PieceType::ROOK,
         chess::PieceType::KNIGHT, chess::PieceType::QUEEN};

  constexpr chess::Color colors[] = {chess::Color::BLACK, chess::Color::WHITE};
}  // namespace

PositionEvaluation::PositionEvaluation() {
  score = 0;
  moves_to_mate = std::numeric_limits<int>::max();
  move = chess::Move::NO_MOVE;
}

PositionEvaluation::PositionEvaluation(double score) : score(score) {
  moves_to_mate = std::numeric_limits<int>::max();
  move = chess::Move::NO_MOVE;
}

PositionEvaluation::PositionEvaluation(double score, int moves_to_mate)
    : score(score), moves_to_mate(moves_to_mate) {
  move = chess::Move::NO_MOVE;
}

PositionEvaluation::PositionEvaluation(double score, int moves_to_mate, chess::Move move)
    : score(score), moves_to_mate(moves_to_mate), move(move) {}

Engine::Engine() : m_os(std::cout){};

Engine::Engine(std::ostream& os) : m_os(os){};

void Engine::send_id() {
  m_os << "id name " << m_id_name << std::endl;
  m_os << "id author " << m_id_author << std::endl;
}

void Engine::set_debug(DebugOption debug_mode) {
  m_debug_mode = debug_mode;
  if (debug_mode == DebugOption::ON) {
    send_info("debug mode on");
  }
}

DebugOption Engine::get_debug() { return m_debug_mode; }

void Engine::send_info(std::string info) { m_os << "info " << info << std::endl; }

void Engine::send_uciok() { m_os << "uciok" << std::endl; }

void Engine::send_isready() { m_os << "readyok" << std::endl; }

void Engine::push_move_uci(std::string uci_move) {
  const std::lock_guard<std::mutex> lock(m_board_mutex);
  chess::Move move = chess::uci::uciToMove(m_board, uci_move);
  m_board.makeMove(move);
  if (m_debug_mode == DebugOption::ON) {
    std::string info = "fen " + get_position();
    send_info(info);
  }
}

void Engine::set_position(std::string fen) {
  const std::lock_guard<std::mutex> lock(m_board_mutex);
  m_board.setFen(fen);
  if (m_debug_mode == DebugOption::ON) {
    std::string info = "fen " + get_position();
    send_info(info);
  }
}

void Engine::set_position_new_game() { set_position(chess::constants::STARTPOS); }

std::string Engine::get_position() { return m_board.getFen(); }

int Engine::get_piece_value(chess::PieceType piece_type) {
  return m_piece_values[static_cast<int>(piece_type)];
}

// NOTE: does not check for checkmate, will always be intmax
// NOTE: board with white up material will always be positive, black negative
PositionEvaluation Engine::static_evaluation() {
  int score = 0;
  for (chess::PieceType piece_type : valued_piece_types) {
    for (chess::Color color : colors) {
      int type_total_score
          = get_piece_value(piece_type) * m_board.pieces(piece_type, color).count();
      if (color == chess::Color::BLACK) {
        score -= type_total_score;
      } else {  // color == chess::Color::WHITE
        score += type_total_score;
      }
    }
  }
  return PositionEvaluation(score);
}

// TODO: turn alpha and beta into PositionEvaluation objects? I think?
PositionEvaluation Engine::minimax(int depth, double alpha, double beta, bool maximizing_player,
                                   bool is_root) {
  if (m_go_params.nodes != -1) {
    if (m_go_params.nodes == 0) {
      return static_evaluation();
    }
    --m_go_params.nodes;
  }
  if (depth == 0 || m_stop_search || out_of_time()) {
    return static_evaluation();
  }
  if (m_board.isRepetition()) {
    return PositionEvaluation(0);  // Draw
  }
  if (m_board.isHalfMoveDraw()) {
    if (m_board.getHalfMoveDrawType().first == chess::GameResultReason::CHECKMATE) {
      if (m_board.sideToMove() == chess::Color::WHITE) {
        return PositionEvaluation(-std::numeric_limits<double>::infinity(), 0);  // Black wins
      }
      return PositionEvaluation(std::numeric_limits<double>::infinity(), 0);  // White wins
    }
    return PositionEvaluation(0);  // Draw
  }

  std::string cur_fen = m_board.getFen();  // TODO: this is for testing - delete this eventually
  chess::Movelist moves;
  chess::movegen::legalmoves(moves, m_board);

  if (moves.size() == 0) {
    if (m_board.inCheck()) {  // checkmate
      if (m_board.sideToMove() == chess::Color::WHITE) {
        return PositionEvaluation(-std::numeric_limits<double>::infinity(), 0);  // Black wins
      }
      return PositionEvaluation(std::numeric_limits<double>::infinity(), 0);  // White wins
    }
    return PositionEvaluation(0);  // Draw
  }

  if (m_debug_mode == DebugOption::OFF) {
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(moves.begin(), moves.end(), g);
  }

  PositionEvaluation eval = PositionEvaluation();
  if (maximizing_player) {
    eval.score = -std::numeric_limits<double>::infinity();
    for (auto it = moves.begin(); it != moves.end(); ++it) {
      if (is_root && m_go_params.search_moves.size() != 0
          && std::count(m_go_params.search_moves.begin(), m_go_params.search_moves.end(), *it)
                 == 0) {
        continue;
      }
      m_board.makeMove(*it);
      std::string move_uci = chess::uci::moveToUci(*it);
      PositionEvaluation cur_eval = minimax(depth - 1, alpha, beta, false, false);
      cur_eval.move = *it;

      if (compare_moves(cur_eval, eval, maximizing_player)) {
        eval = cur_eval;
      }
      m_board.unmakeMove(*it);
      if (eval.score >= beta) {
        break;
      }
      alpha = std::max(alpha, eval.score);
    }
    if (eval.moves_to_mate != std::numeric_limits<int>::max()) {
      eval.moves_to_mate++;
    }
    return eval;
  } else {  // minimizing player
    eval.score = std::numeric_limits<double>::infinity();
    for (auto it = moves.begin(); it != moves.end(); ++it) {
      if (is_root && m_go_params.search_moves.size() != 0
          && std::count(m_go_params.search_moves.begin(), m_go_params.search_moves.end(), *it)
                 == 0) {
        continue;
      }
      m_board.makeMove(*it);
      std::string move_uci = chess::uci::moveToUci(*it);
      PositionEvaluation cur_eval = minimax(depth - 1, alpha, beta, true, false);
      cur_eval.move = *it;

      if (compare_moves(cur_eval, eval, maximizing_player)) {
        eval = cur_eval;
      }
      m_board.unmakeMove(*it);
      if (eval.score <= alpha) {
        break;
      }
      beta = std::min(beta, eval.score);
    }
    if (eval.moves_to_mate != std::numeric_limits<int>::max()) {
      eval.moves_to_mate++;
    }
    return eval;
  }
}

chess::Move Engine::find_move(GoParameters go_params) {
  const std::lock_guard<std::mutex> lock_board(m_board_mutex);
  m_go_params = go_params;

  m_stop_search = false;

  PositionEvaluation best_move = PositionEvaluation();
  bool maximizing_player = m_board.sideToMove() == chess::Color::WHITE;

  int search_depth = m_go_params.depth;
  if (m_go_params.infinite) {
    search_depth = std::numeric_limits<int>::max();
  }

  // set search time (if specified)
  set_stop_time();

  for (int ply = 1; ply <= search_depth; ++ply) {
    best_move = minimax(ply, -std::numeric_limits<double>::infinity(),
                        std::numeric_limits<double>::infinity(), maximizing_player, true);
    std::string best_move_uci = chess::uci::moveToUci(best_move.move);
    if (m_stop_search || m_go_params.nodes == 0 || out_of_time()) {
      break;
    }
    {
      const std::lock_guard<std::mutex> lock_best_move(m_best_move_mutex);
      m_best_move = best_move.move;
    }

    send_search_info(best_move, ply);

    if (best_move.moves_to_mate != std::numeric_limits<int>::max()) {
      break;
    }
  }

  if (m_go_params.infinite) {
    while (true) {
      if (m_stop_search) {
        break;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
  }

  m_stop_time.reset();

  const std::lock_guard<std::mutex> lock_best_move(m_best_move_mutex);
  m_os << "bestmove " << chess::uci::moveToUci(m_best_move) << std::endl;
  return m_best_move;
}

void Engine::send_search_info(PositionEvaluation best_move, int ply) {
  std::string search_info = "score ";
  if (best_move.moves_to_mate == std::numeric_limits<int>::max()) {  //
    int score = best_move.score * 100;                               // centipawns
    search_info += "cp " + std::to_string(score);
  } else {
    int score = best_move.moves_to_mate / 2;
    if (best_move.score < 0) {
      score *= -1;
    }
    search_info += "mate " + std::to_string(score);  // full moves (plys / 2)
  }
  search_info += " depth " + std::to_string(ply) += " pv " + chess::uci::moveToUci(best_move.move);

  send_info(search_info);
}

bool Engine::compare_moves(PositionEvaluation a, PositionEvaluation b, bool maximizing_player) {
  if (a.move == chess::Move::NO_MOVE && b.move != chess::Move::NO_MOVE) {
    return false;
  } else if (a.move != chess::Move::NO_MOVE && b.move == chess::Move::NO_MOVE) {
    return true;
  }

  if (maximizing_player) {
    if (a.moves_to_mate == b.moves_to_mate) {
      return a.score > b.score;
    } else {  // must be a checkmate
      if (a.score == b.score) {
        if (a.score < 0) {
          return a.moves_to_mate > b.moves_to_mate;
        } else {
          return a.moves_to_mate < b.moves_to_mate;
        }
      } else if (a.score == std::numeric_limits<double>::infinity()
                 || b.score == -std::numeric_limits<double>::infinity()) {
        return true;
      } else {
        return false;
      }
    }
  } else {  // minimizing_player
    if (a.moves_to_mate == b.moves_to_mate) {
      return a.score < b.score;
    } else {  // must be a checkmate
      if (a.score == b.score) {
        if (a.score < 0) {
          return a.moves_to_mate < b.moves_to_mate;
        } else {
          return a.moves_to_mate > b.moves_to_mate;
        }
      } else if (a.score == -std::numeric_limits<double>::infinity()
                 || b.score == std::numeric_limits<double>::infinity()) {
        return true;
      } else {
        return false;
      }
    }
  }
}

chess::Move Engine::get_best_move() {
  const std::lock_guard<std::mutex> lock_best_move(m_best_move_mutex);
  return m_best_move;
}

void Engine::stop_search() { m_stop_search = true; }

chess::Board Engine::get_board() {
  const std::lock_guard<std::mutex> lock(m_board_mutex);
  return m_board;
}

void Engine::set_stop_time() {
  // calculate time engine should execute
  bool is_white = m_board.sideToMove() == chess::Color::WHITE;
  std::chrono::duration<double> search_duration;
  std::chrono::duration<double> movetime_param = std::chrono::milliseconds(m_go_params.movetime);
  if (is_white) {
    search_duration = std::chrono::milliseconds(m_go_params.winc + m_go_params.wtime / 30);
  } else {  // is black
    search_duration = std::chrono::milliseconds(m_go_params.binc + m_go_params.btime / 30);
  }
  if (search_duration == std::chrono::milliseconds(0)
      && movetime_param == std::chrono::milliseconds(0)) {
    const std::lock_guard<std::mutex> lock_think_time(m_max_think_time_mutex);
    search_duration = m_max_think_time;
  } else if (search_duration == std::chrono::milliseconds(0)
             && movetime_param != std::chrono::milliseconds(0)) {
    search_duration = std::chrono::milliseconds(m_go_params.movetime);
  } else if (search_duration != std::chrono::milliseconds(0)
             && movetime_param != std::chrono::milliseconds(0)) {
    search_duration = std::min(search_duration, movetime_param);
  }
  {
    const std::lock_guard<std::mutex> lock_think_time(m_max_think_time_mutex);
    search_duration = std::min(search_duration, m_max_think_time);
  }

  // calculate time the engine should stop executing "go"
  std::chrono::time_point<std::chrono::steady_clock> stop_time = std::chrono::steady_clock::now();
  stop_time += std::chrono::duration_cast<std::chrono::milliseconds>(search_duration);
  m_stop_time.emplace(stop_time);
}

bool Engine::out_of_time() {
  if (!m_stop_time.has_value()) {
    return false;
  }
  if (m_stop_time.value() < std::chrono::steady_clock::now()) {
    return true;
  }
  return false;
}

void Engine::set_max_think_time(int think_time_ms) {
  const std::lock_guard<std::mutex> lock_think_time(m_max_think_time_mutex);
  m_max_think_time = std::chrono::milliseconds(think_time_ms);
}