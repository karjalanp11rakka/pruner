#pragma once

#include <array>
#include <vector>

#include <moveMaker.hpp>

enum class SlidingPieceType
{
   rook,
   bishop
};
class Engine;
class MoveGenerator
{
public:
   MoveGenerator(Board& board);
   [[nodiscard]] MoveMaker generate(MoveMaker::OrderingData&& orderingData);
   void unmakeMove();
   void makeNullMove();
   [[nodiscard]] CaptureMoveMaker generateCaptures();
   [[nodiscard]] bool isCheck(bool whiteToMove) const;
   [[nodiscard]] bool moveIsDraw(Board::Move move);
   template<SlidingPieceType T>
   class SlidingPieceMoveIndexes
   {
   public:
      SlidingPieceMoveIndexes();
      Board::Bitboard at(std::size_t index, Board::Bitboard ownOccupation,
         Board::Bitboard opponentOccupation) const;
   private:
      const std::array<Board::Bitboard, 64>* m_blockerMasks {};
      std::array<std::vector<Board::Bitboard>, 64> m_blockerBitboards {},
         m_magicMovevementTable {};
      std::array<std::uint64_t, 64> m_magics {};
   };
   const std::array<Board::Bitboard, 64>& getKnightMovementTable() const;
   const std::array<Board::Bitboard, 64>& getKingMovementTable() const;
   const SlidingPieceMoveIndexes<SlidingPieceType::rook>&
      getRookMoveIndexes() const;
   const SlidingPieceMoveIndexes<SlidingPieceType::bishop>&
      getBishopMoveIndexes() const;
private:
   Board& m_board;
   SlidingPieceMoveIndexes<SlidingPieceType::rook> m_rookMoveIndexes {};
   SlidingPieceMoveIndexes<SlidingPieceType::bishop> m_bishopMoveIndexes {};
   void generate(MoveMakerBase& maker) const;
   bool isThreatened(std::size_t index, Piece::Color color) const;
   friend class MoveMakerBase;
   friend class MoveMaker;
   friend class CaptureMoveMaker;
};
