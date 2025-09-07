#pragma once

#include <vector>
#include <cstddef>
#include <array>

#include <common.hpp>
#include <ibv.hpp>
#include <board.hpp>
#include <moveGenerator.hpp>

class MoveGenerator;
inline constexpr ibv::Score operator""_p(unsigned long long value)
{
   return value * 100;
}
inline constexpr ibv::Score operator""_cp(unsigned long long value)
{
   return value;
}
class Evaluator
{
public:
   Evaluator(const Board& board, const MoveGenerator& moveGenerator);
   static ibv::Score getPieceTypeValue(Piece::Type piece);
   ibv::Score evaluate() const;
   bool possibleZugzwang() const;
private:
   using Phase = int;
   using AttackScore = std::size_t;
   static constexpr Phase PHASE_SCALE = 256;
   struct FileData
   {
      struct PawnData
      {
         std::size_t count {}, firstRank {}, lastRank {};
      };
      std::array<PawnData, 2> pawnData {};
      std::array<int, 2> rookCount {}, queenCount {};
   };
   using PieceFrequency = std::array<int, Piece::COLOR_MASK
      | Piece::TYPE_MASK>;
   static constexpr auto PAWN_VALUE = 1_p, ROOK_VALUE = 520_cp, 
      KNIGHT_VALUE = 325_cp, BISHOP_VALUE = 340_cp, QUEEN_VALUE = 950_cp;
   const Board& m_board;
   const MoveGenerator& m_moveGenerator;
   [[nodiscard]] Phase getPhase(PieceFrequency& pieceFrequency) const;
   Board::Bitboard getKingZone(std::size_t index, Piece::Color color) const;
   template<Piece::Type T>
   void addKingZoneAttacker(int& attackerCount,
      AttackScore& attackScore, Board::Bitboard attackBitboard,
      Board::Bitboard kingZone) const;
   void evaluateKingZoneAttack(const std::array<int, 2>& attackerCount,
      const std::array<AttackScore, 2>& attackScore, ibv::Score& evaluation)
      const;
   void evaluateFileData(const std::array<FileData, 8>& files,
      ibv::Score& openingEvaluation, ibv::Score& endgameEvaluation) const;
};