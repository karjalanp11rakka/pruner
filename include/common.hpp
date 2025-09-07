#pragma once

#include <cstdint>

inline constexpr std::size_t INVALID_INDEX = 64;//63 max
struct Piece
{
public:
   static constexpr std::uint8_t COLOR_MASK = 0b1, TYPE_MASK = 0b1110;
   enum Type : std::uint8_t
   {
      pawn = 1 << 1,
      rook = 2 << 1,
      knight = 3 << 1,
      bishop = 4 << 1,
      queen = 5 << 1,
      king = 6 << 1,
      none = 7 << 1
   };
   static_assert(none <= TYPE_MASK);
   enum Color : std::uint8_t
   {
      black = 0,
      white = COLOR_MASK
   };
   constexpr Piece()
      : m_data(none) {}
   constexpr Piece(Type piece, Color color = white)
      : m_data(0)
   {
      m_data |= piece;
      m_data |= color;
   }
   constexpr Piece(const Piece& piece)
   {
      m_data = piece.m_data;
   }
   constexpr Piece& operator=(Piece piece)
   {
      m_data = piece.m_data;
      return *this;
   }
   constexpr operator std::uint8_t() const
   {
      return m_data;
   }
   constexpr Type getPiece() const
   {
      return static_cast<Type>(m_data & TYPE_MASK);
   }
   constexpr Color getColor() const
   {
      return static_cast<Color>(m_data & COLOR_MASK);
   }
private:
   std::uint8_t m_data {};
};
constexpr inline char pieceToChar(Piece::Type piece)
{
   switch(piece)
   {
      using enum Piece::Type;
   case pawn:
      return 'p';
   case rook:
      return 'r';
   case knight:
      return 'n';
   case bishop:
      return 'b';
   case queen:
      return 'q';
   case king:
      return 'k';
   case none:
      return '#';
   }
}
struct GameState
{
   using Flags = std::uint8_t;
   static constexpr Flags WHITE_TO_MOVE = 1 << 0;
   static constexpr Flags WHITE_CASTLE_K = 1 << 1,
      WHITE_CASTLE_Q = 1 << 2, BLACK_CASTLE_K = 1 << 3,
      BLACK_CASTLE_Q = 1 << 4;
   static constexpr Flags MAX_FLAGS_VALUE = WHITE_TO_MOVE | WHITE_CASTLE_K
      | WHITE_CASTLE_Q | BLACK_CASTLE_K | BLACK_CASTLE_Q;
   Flags flags {};
   std::uint8_t enPassantTarget {};
   std::uint16_t halfMoveClock {};
   constexpr bool operator==(GameState gameState)
   {
      return gameState.flags == flags
         && gameState.enPassantTarget == enPassantTarget
         && gameState.halfMoveClock == halfMoveClock;
   }
};
inline constexpr GameState INVALID_GAME_STATE
   = {.flags = GameState::MAX_FLAGS_VALUE + 1};