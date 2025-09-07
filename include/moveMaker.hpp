#pragma once

#include <limits>

#include <board.hpp>

inline constexpr std::size_t MAX_MOVES_COUNT = 218;
class MoveGenerator;
class MoveMakerBase
{
public:
   bool makeMove(Board::Move& move, bool* isQuiet = nullptr);
protected:
   struct MoveEntry
   {
      using Score = unsigned int;
      static constexpr Score MAX_SCORE
         = std::numeric_limits<unsigned int>::max() / 2;
      Board::Move move {};
      Score score {};
      bool isQuiet {};
   };
   MoveMakerBase(MoveGenerator& generator);
   virtual void addMoveEntry(Board::Move move, bool promote = false,
      bool enPassant = false) = 0;
   void addPromoteMoveEntry(MoveEntry moveEntry);
   static MoveEntry::Score getCaptureScore(Piece::Type piece,
      Piece::Type capture);
   std::vector<MoveEntry> m_moveEntries;
   MoveGenerator& m_generator;
private:
   std::vector<MoveEntry>::iterator m_moveEntriesIterator;
   friend class MoveGenerator;
};
//[turn][move.from][move.to]
template<typename T>
using ButterflyBoard = std::array<std::array<std::array<T, 64>,
   64>, 2>;
class MoveMaker : public MoveMakerBase
{
public:
   struct OrderingData
   {
      using KillerMoves = std::array<Board::Move, 2>; 
      GameState state;
      Board::Move principalVariation {}, hashMove {}, lastMove {};
      KillerMoves killerMoves {};
      ButterflyBoard<int>& historyHeuristicTable;
      ButterflyBoard<Board::Move>& countermoveHeuristicTable;
   };
private:
   MoveMaker(MoveGenerator& generator, OrderingData&& orderingData);
   void addMoveEntry(Board::Move move, bool promote, bool enPassant) override;
   OrderingData m_orderingData;
   friend class MoveGenerator;
};
class CaptureMoveMaker : public MoveMakerBase
{
private:
   using MoveMakerBase::MoveMakerBase;
   void addMoveEntry(Board::Move move, bool promote, bool enPassant) override;
};