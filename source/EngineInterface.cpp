#include "engine/EngineInterface.hpp"

#include <iostream>
#include <sstream>
#include <thread>
#include <vector>

#include "engine/Command.hpp"

EngineInterface::EngineInterface() : plumbot(std::cout) {};

EngineInterface::EngineInterface(std::ostream& os) : plumbot(os) {};

EngineInterface::~EngineInterface() {
  stop_cmd();
};

std::vector<std::string> EngineInterface::vectorize_options(const std::string uci_options) {
  std::stringstream ss(uci_options);
  std::istream_iterator<std::string> begin(ss);
  std::istream_iterator<std::string> end;
  std::vector<std::string> v_options(begin, end);
  return v_options;
}

std::vector<std::string> EngineInterface::vectorize_options_with_fen(
    const std::string uci_options) {
  std::vector<std::string> v_options = vectorize_options(uci_options);
  if (v_options.at(0) != "startpos") {
    for (size_t i = 2; i < 7; ++i) {  // re-form fen as 1 indexed option
      v_options.at(1) += " " + v_options.at(i);
    }
    v_options.erase(v_options.begin() + 2, v_options.begin() + 7);
  }
  return v_options;
}

void EngineInterface::process_command(const std::string uci_input) {
  // TODO: functionize
  const std::string delimiter = " ";
  size_t command_end_index = uci_input.find(delimiter);
  std::string uci_command_text = "";
  std::string uci_options = "";
  if (command_end_index != std::string::npos) {
    uci_command_text = uci_input.substr(0, command_end_index);
    uci_options = uci_input.substr(command_end_index + 1);
  } else {
    uci_command_text = uci_input;
    uci_options = "";
  }

  auto uci_command_it = uci_commands.find(uci_command_text);
  if (uci_command_it == uci_commands.end()) {
    // TODO: handle error
  }
  UCICommand uci_command = uci_command_it->second;

  // if stop, we let stop_cmd join the thread, and force go to finish
  // otherwise, wait for go to finish here
  if(uci_command != UCICommand::STOP && go_thread.joinable()) { 
    go_thread.join();
  }

  switch (uci_command) {
    default:
      break;
    case UCICommand::DEBUG:
      debug_cmd(vectorize_options(uci_options));
      break;
    case UCICommand::GO: {
      static std::vector<std::string> go_options = std::vector<std::string>();
      go_options = vectorize_options(uci_options);
      go_thread = std::thread([&]() { go_cmd(go_options); });
      if (execution_mode == ExecutionOption::SEQUENTIAL) {
        go_thread.join();
      }
      break;
    }
    case UCICommand::ISREADY:
      isready_cmd();
      break;
    case UCICommand::PONDERHIT:
      break;
    case UCICommand::POSITION:
      position_cmd(vectorize_options_with_fen(uci_options));
      break;
    case UCICommand::QUIT:
      break;
    case UCICommand::REGISTER:
      break;
    case UCICommand::SETOPTION:
      setoption_cmd(vectorize_options(uci_options));
      break;
    case UCICommand::STOP:
      stop_cmd();
      break;
    case UCICommand::UCI:
      uci_cmd();
      break;
    case UCICommand::UCINEWGAME:
      break;
  }
}

void EngineInterface::uci_cmd() {
  plumbot.send_id();
  plumbot.send_uciok();
}

void EngineInterface::debug_cmd(const std::vector<std::string>& uci_options) {
  if (uci_options.size() != 1) {
    // TODO: error
  }
  if (uci_options.at(0) == "on") {
    plumbot.set_debug(DebugOption::ON);
  } else if (uci_options.at(0) == "off") {
    plumbot.set_debug(DebugOption::OFF);
  } else {
    // TODO: error
  }
}

void EngineInterface::isready_cmd() { plumbot.send_isready(); }

void EngineInterface::position_cmd(const std::vector<std::string>& uci_options) {
  if (uci_options.size() == 0) {
    // TODO: error
  }
  if (uci_options.at(0) == "startpos") {
    plumbot.set_position_new_game();
  } else {
    plumbot.set_position(uci_options[1]);
  }
  for (size_t i = 2; i < uci_options.size(); ++i) {  // moves start after fen
    plumbot.push_move_uci(uci_options[i]);
  }
}

// TODO: set go options as member variables?
GoParameters EngineInterface::parse_go_options(const std::vector<std::string>& uci_options) {
  std::vector<chess::Move> search_moves;
  GoParameters go_params;

  for (auto option_it = uci_options.begin(); option_it != uci_options.end(); ++option_it) {
    if (go_options.find(*option_it) != go_options.end()) {
      GoOption go_option = go_options.at(*option_it);
      switch (go_option) {
        case GoOption::SEARCHMOVES:
          for (auto searchmove_it = option_it + 1;
               searchmove_it != uci_options.end()
               && go_options.find(*searchmove_it) == go_options.end();
               ++searchmove_it) {
            search_moves.push_back(chess::uci::uciToMove(plumbot.get_board(), *searchmove_it));
          }
          break;
        case GoOption::PONDER:
          go_params.ponder = true;
          break;
        case GoOption::WTIME:
          go_params.wtime = std::stoi(*(++option_it));
          break;
        case GoOption::BTIME:
          go_params.btime = std::stoi(*(++option_it));
          break;
        case GoOption::WINC:
          go_params.winc = std::stoi(*(++option_it));
          break;
        case GoOption::BINC:
          go_params.binc = std::stoi(*(++option_it));
          break;
        case GoOption::MOVESTOGO:
          go_params.movestogo = std::stoi(*(++option_it));
          break;
        case GoOption::DEPTH:
          go_params.depth = std::stoi(*(++option_it));
          break;
        case GoOption::NODES:
          go_params.nodes = std::stoi(*(++option_it));
          break;
        case GoOption::MOVETIME:
          go_params.movetime = std::stoi(*(++option_it));
          break;
        case GoOption::INFINITE:
          go_params.infinite = true;
          break;
      }
    }
  }
  go_params.search_moves = search_moves;
  return go_params;
}

void EngineInterface::go_cmd(const std::vector<std::string>& uci_options) {
  GoParameters go_params = parse_go_options(uci_options);
  plumbot.find_move(go_params);
}

void EngineInterface::stop_cmd() {
  if(go_thread.joinable()) {
    plumbot.stop_search();
    go_thread.join();
  }
}

void EngineInterface::set_execution(std::string execution_option) {
  auto execution_it = execution_options.find(execution_option);
  if (execution_it == execution_options.end()) {
    std::cerr << "Error: execution must be set to either \"sequential\" or \"concurrent\"."
              << std::endl;
    return;
  }
  ExecutionOption option = execution_it->second;
  execution_mode = option;
}

void EngineInterface::setoption_cmd(const std::vector<std::string>& options) {
  if (options.size() < 4) {
    std::cerr << "Error: malformatted setoption command" << std::endl;
    return;
  }
  std::string option_name = options.at(1);
  std::string value = options.at(3);  // NOTE: doesn't allow for spaces in value field

  auto option_it = set_options.find(option_name);
  if (option_it == set_options.end()) {
    std::cerr << "Error: malformatted setoption command" << std::endl;
    return;
  }
  SetOption option = option_it->second;

  switch (option) {
    default:
      break;
    case SetOption::EXECUTION:
      set_execution(value);
      break;
    case SetOption::MAXTHINK:
      set_maxthink(value);
  }
}

void EngineInterface::set_maxthink(std::string maxthink_time_ms) {
  plumbot.set_max_think_time(stoi(maxthink_time_ms));
}