#pragma once

#include <array>
#include <vector>
#include <string_view>
#include <string>
#include <cstddef>
#include <cstdint>

#include <common.hpp>
#include <boardHash.hpp>

class Board
{
public:
   struct Move
   {
      std::uint8_t from {}, to {};
      Piece::Type promote {};
      constexpr Move()
         : from(INVALID_INDEX), to(INVALID_INDEX), promote(Piece::none) {}
      constexpr Move(std::size_t fromIndex, std::size_t toIndex,
         Piece::Type promotePiece = Piece::none)
         : from(fromIndex), to(toIndex), promote(promotePiece) {}
      constexpr bool operator==(Move move)
      {
         return move.from == from && move.to == to;
      }
      std::string toString() const
      {
         std::string promotionString = promote == Piece::none
            ? "" : std::string(1, pieceToChar(promote)); 
         return indexToAlgebraic(from) + indexToAlgebraic(to)
            + promotionString;
      }
   };
   using Bitboard = std::uint64_t;
   struct Bitboards
   {
   public:
      constexpr Bitboard getPieceBoard(Piece piece) const
      {
         return m_piecesBoard[piece];
      }
      constexpr Bitboard getOccupationBoard(Piece::Color color) const
      {
         return m_occupationBoard[color];
      }
   private:
      constexpr void togglePiece(std::size_t index, Piece piece)
      {
         index = 1ULL << index;
         m_piecesBoard[piece] ^= index;
         m_occupationBoard[piece.getColor()] ^= index;
      }
      std::array<Bitboard, Piece::TYPE_MASK | Piece::COLOR_MASK> m_piecesBoard
         {};
      std::array<Bitboard, 2> m_occupationBoard {};
      friend class Board;
   };
   //uci interface
   Piece operator[](std::size_t index) const;
   bool init(std::string_view moves);
   bool initFEN(std::string_view fenMoves);
   GameState getGameState() const;
   const Bitboards& getBitboards() const;
   BoardHash::Hash getHash() const;
   Move getLatestMove() const;
   //engine interface
   void makeMove(Move move);
   void unmakeMove();
   void makeNullMove();
   [[nodiscard]] bool isDraw() const;
   static std::string indexToAlgebraic(std::size_t index);
private:
   struct MoveRecord
   {
      using Flags = std::uint8_t;
      static constexpr Flags CAPTURED_PIECE_MASK = Piece::TYPE_MASK,
         PROMOTION_MASK = Piece::COLOR_MASK;
      GameState lastState {};
      std::uint8_t from {}, to {};
      Flags flags {};
      BoardHash::Hash lastHash {};
   };
   Bitboards m_bitboards {};
   std::array<Piece, 64> m_pieces;
   std::vector<MoveRecord> m_moveRecords;
   GameState m_state {};
   BoardHash m_boardHash {};
   static std::size_t algebraicToIndex(std::string_view algebraic);
   void generateBitboards();
   bool makeMoves(std::string_view moves);
   void setPiece(std::size_t index, Piece newPiece);
#ifndef NDEBUG
public:
   void printBoard() const;
   static void printBitboard(Bitboard bitboard);
#endif
};
inline constexpr Board::Move INVALID_MOVE = {};