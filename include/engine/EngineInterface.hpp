#pragma once

#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "Command.hpp"
#include "Engine.hpp"

class EngineInterface {
public:
  EngineInterface();

  EngineInterface(std::ostream& os);

  ~EngineInterface();

  /**
   * @brief Interprets UCI commands and forwards to chess engine
   * @param uci_input the command line input to be parsed as UCI (does not include newline char)
   * @param os stream for command output, defaults to std::cout (use stringstream for testing)
   * @return a string of expected UCI output
   */
  void process_command(const std::string uci_input);

private:
  std::vector<std::string> vectorize_options(const std::string uci_options);

  std::vector<std::string> vectorize_options_with_fen(const std::string uci_options);

  GoParameters parse_go_options(const std::vector<std::string>& uci_options);

  void uci_cmd();

  void debug_cmd(const std::vector<std::string>& uci_options);

  void isready_cmd();

  void setoption_cmd(const std::vector<std::string>& options);

  std::string register_cmd();

  std::string ucinewgame_cmd();

  void position_cmd(const std::vector<std::string>& uci_options);

  void go_cmd(const std::vector<std::string>& uci_options);

  void stop_cmd();

  std::string ponderhit_cmd();

  std::string quit_cmd();

  void set_execution(std::string execution_option);

  void set_maxthink(std::string maxthink_time_ms);

  std::thread go_thread;

  Engine plumbot = Engine();

  ExecutionOption execution_mode = ExecutionOption::CONCURRENT;

  const std::unordered_map<std::string, UCICommand> uci_commands{
      {"uci", UCICommand::UCI},           {"debug", UCICommand::DEBUG},
      {"isready", UCICommand::ISREADY},   {"setoption", UCICommand::SETOPTION},
      {"register", UCICommand::REGISTER}, {"ucinewgame", UCICommand::UCINEWGAME},
      {"position", UCICommand::POSITION}, {"go", UCICommand::GO},
      {"stop", UCICommand::STOP},         {"ponderhit", UCICommand::PONDERHIT},
      {"quit", UCICommand::QUIT}};

  const std::unordered_map<std::string, DebugOption> debug_options{{"on", DebugOption::ON},
                                                                   {"off", DebugOption::OFF}};

  const std::unordered_map<std::string, GoOption> go_options{{"searchmoves", GoOption::SEARCHMOVES},
                                                             {"ponder", GoOption::PONDER},
                                                             {"wtime", GoOption::WTIME},
                                                             {"btime", GoOption::BTIME},
                                                             {"winc", GoOption::WINC},
                                                             {"binc", GoOption::BINC},
                                                             {"movestogo", GoOption::MOVESTOGO},
                                                             {"depth", GoOption::DEPTH},
                                                             {"nodes", GoOption::NODES},
                                                             {"movetime", GoOption::MOVETIME},
                                                             {"infinite", GoOption::INFINITE}};

  const std::unordered_map<std::string, RegisterOption> register_options{
      {"later", RegisterOption::LATER},
      {"name", RegisterOption::NAME},
      {"code", RegisterOption::CODE}};

  const std::unordered_map<std::string, SetOption> set_options{{"execution", SetOption::EXECUTION},
                                                               {"maxthink", SetOption::MAXTHINK}};

  const std::unordered_map<std::string, ExecutionOption> execution_options{
      {"concurrent", ExecutionOption::CONCURRENT},
      {"sequential", ExecutionOption::SEQUENTIAL}};
};
