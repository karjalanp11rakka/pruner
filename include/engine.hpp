#pragma once

#include <type_traits>
#include <limits>
#include <vector>
#include <utility>
#include <array>
#include <thread>
#include <chrono>

#include <board.hpp>
#include <transpositionTable.hpp>
#include <ibv.hpp>
#include <evaluator.hpp>
#include <moveGenerator.hpp>

class Engine
{
public:
   class Line
   {
   public:
      Line(int depth = 0);
      Line(Board::Move move, const Line& line = {});
      Board::Move operator[](std::size_t index) const;
      std::size_t size() const;
   private:
      int m_capacity;
      std::vector<Board::Move> m_moves; 
   };
   struct SearchSettings
   {
      int depth = 100, maxNodes = -1;
      std::chrono::steady_clock::duration maxSearchTime = 
         std::chrono::hours(24 * 365 * 100);
      bool infinite {};
   };
   static constexpr std::size_t KILLER_MOVES_ARRAY_SIZE = 100;
   using KillerMovesArray = std::array<MoveMaker::OrderingData::KillerMoves,
      KILLER_MOVES_ARRAY_SIZE>;
   Engine(Board& board);
   void reset();
   Board::Move go(std::stop_token stopToken, SearchSettings searchSettings);
   void setDebug(bool on);
private:
   static constexpr ibv::Score ABORT_SEARCH_SCORE = ibv::MAX + 4;
   const Board& m_board;
   MoveGenerator m_moveGenerator;
   Evaluator m_evaluator;
   TranspositionTable<size64MB> m_transpositionTable;
   KillerMovesArray m_killerMovesArray;
   ButterflyBoard<int> m_historyHeuristicTable {};
   ButterflyBoard<Board::Move> m_countermoveHeuristicTable {};
   bool m_debug {};
   int m_initialDepth {}, m_nodeCounter {}, m_maxNodes {};
   std::chrono::time_point<std::chrono::steady_clock>
      m_searchStartTime {};
   std::chrono::steady_clock::duration m_maxSearchTime {};
   template<bool PV = true>
   ibv::Score search(std::stop_token stopToken, int depth,
      Line& line, ibv::Score alpha = ibv::MIN, ibv::Score beta = ibv::MAX,
      bool nullMove = false);
   ibv::Score quiescenceSearch(ibv::Score alpha, ibv::Score beta);
   ibv::Score evaluateNoMoves(int depth) const;
   bool shouldStop(std::stop_token stopToken) const;
};