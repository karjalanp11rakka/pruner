#pragma once

#include <thread>
#include <optional>
#include <chrono>

#include <board.hpp>
#include <engine.hpp>

class UCIManager
{
public:
   static constexpr char NAME[] = "Pruner",
      AUTHOR[] = "Karjalanp11rakka";
   struct Info
   {
      std::optional<int> depth {};
      Engine::Line* line = nullptr;
      std::optional<int> score {};
      std::optional<int> mate {};
      bool lowerBound {};
      bool upperBound {};
      std::optional<int> nodes {};
      std::optional<std::chrono::milliseconds::rep> time {};
      std::optional<int> nodesPerSecondSearched {};
   };   
   UCIManager();
   static void sendInfo(Info info);
   void run();
private:
   Board m_board;
   Engine m_engine;
   std::jthread m_engineThread;
};