#include <string>
#include <iostream>
#include <print>
#include <functional>

#include <uciManager.hpp>
#include <wordIterator.hpp>

using namespace std::chrono_literals;
UCIManager::UCIManager()
   : m_engine(m_board)
{
   m_board.init("");
}
void UCIManager::sendInfo(Info info)
{
   std::string result = "info";
   result.reserve(200);
   if(info.depth) result += " depth " + std::to_string(info.depth.value());
   if(info.line)
   {
      result += " pv";
      for(std::size_t i {}; i < info.line->size(); ++i)
         result += " " + (*info.line)[i].toString();
   }
   if(info.score) result += " score cp " + std::to_string(info.score.value());
   else if(info.mate) result += " score mate "
      + std::to_string(info.mate.value());
   else if(info.lowerBound)
      result += " score lowerbound";
   else if(info.upperBound)
      result += " score upperbound";
   if(info.nodes) result += " nodes " + std::to_string(info.nodes.value());
   if(info.time) result += " time " + std::to_string(info.time.value());
   if(info.nodesPerSecondSearched) result += " nps "
      + std::to_string(info.nodesPerSecondSearched.value());
   std::cout << result << std::endl;
}
void UCIManager::run()
{
   std::string line;
   while(std::getline(std::cin, line))
   {
      WordIterator wordIterator(line);
      if(!wordIterator.next()) continue;
      auto word = wordIterator.getWord();
      if(word == "quit")
      {
         if(m_engineThread.joinable())
         {
            m_engineThread.request_stop();
            m_engineThread.join();
         }
         break;
      }
      if(word == "uci")
      {
         std::println("id name {}", NAME);
         std::println("id author {}", AUTHOR);
         std::println("uciok");
      }
      else if(word == "debug")
      {
         if(!wordIterator.next()) continue;
         word = wordIterator.getWord();
         if(word == "on") m_engine.setDebug(true);
         else if(word == "off") m_engine.setDebug(false);
      }
      else if(word == "isready")
      {
         if(m_engineThread.joinable()) m_engineThread.join();
         std::println("readyok");
      }
      else if(word == "ucinewgame")
      {
         if(m_engineThread.joinable()) m_engineThread.join();
         m_board.init("");
         m_engine.reset();
      }
      else if(word == "position")
      {
         if(m_engineThread.joinable()) m_engineThread.join();
         if(!wordIterator.next()) continue;
         word = wordIterator.getWord();
         if(word == "startpos")
         {
            if(!wordIterator.next()) continue;
            word = wordIterator.getWord();
            if(word != "moves") continue;
            m_board.init(wordIterator.getRest());
         }
         else if(word == "fen") m_board.initFEN(wordIterator.getRest());
      }
      else if(word == "go")
      {
         if(m_engineThread.joinable()) m_engineThread.join();
         auto gameState = m_board.getGameState();
         Engine::SearchSettings settings {};
         std::chrono::steady_clock::duration time = 0ms, increment {};
         bool searchTimeSet {};
         while(wordIterator.next())
         {
            word = wordIterator.getWord();
            if(word == "wtime")
            {
               if((gameState.flags & GameState::WHITE_TO_MOVE) == 0) continue;
               if(!wordIterator.next()) continue;
               word = wordIterator.getWord();
               time = std::chrono::milliseconds(std::stoi(std::string(word)));
            }
            else if(word == "btime")
            {
               if(gameState.flags & GameState::WHITE_TO_MOVE) continue;
               if(!wordIterator.next()) continue;
               word = wordIterator.getWord();
               time = std::chrono::milliseconds(std::stoi(std::string(word)));
            }
            else if(word == "winc")
            {
               if((gameState.flags & GameState::WHITE_TO_MOVE) == 0) continue;
               if(!wordIterator.next()) continue;
               word = wordIterator.getWord();
               increment
                  = std::chrono::milliseconds(std::stoi(std::string(word)));
            }
            else if(word == "binc")
            {
               if(gameState.flags & GameState::WHITE_TO_MOVE) continue;
               if(!wordIterator.next()) continue;
               word = wordIterator.getWord();
               increment
                  = std::chrono::milliseconds(std::stoi(std::string(word)));
            }
            else if(word == "depth")
            {
               if(!wordIterator.next()) continue;
               word = wordIterator.getWord();
               settings.depth = std::stoi(std::string(word));
            }
            else if(word == "nodes")
            {
               if(!wordIterator.next()) continue;
               word = wordIterator.getWord();
               settings.maxNodes = std::stoi(std::string(word));
            }
            else if(word == "movetime")
            {
               if(!wordIterator.next()) continue;
               searchTimeSet = true;
               word = wordIterator.getWord();
               settings.maxSearchTime
                  = std::chrono::milliseconds(std::stoi(std::string(word)));
            }
            else if(word == "infinite")
               settings.infinite = true;
         }
         if(!searchTimeSet && !settings.infinite
            && time != 0ms)
            settings.maxSearchTime = time / 20 + increment / 2;
         m_engineThread = std::jthread([settings, this](
            std::stop_token stopToken)
         {
            auto move = m_engine.go(stopToken, settings);
            if(move != INVALID_MOVE)
            {
               std::println("bestmove {}", move.toString());
               std::cout << std::flush;
            }
            else std::println("bestmove 0000");
         });
      }
      else if(word == "stop")
      {
         if(m_engineThread.joinable()) m_engineThread.request_stop();
      }
   }
}