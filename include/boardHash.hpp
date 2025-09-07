#pragma once

#include <cstdint>

#include <boardHashKeys.hpp>

class Board;
class BoardHash
{
public:
   using Hash = BoardHashKeys::Key;
   BoardHash() = default;
   BoardHash(const Board& board);
   operator Hash() const;
private:
   static constexpr BoardHashKeys m_keys {};
   Hash m_hash {};
   void togglePiece(std::size_t index, Piece piece);
   void setState(GameState state, GameState previousState
      = INVALID_GAME_STATE);
   friend class Board;
};