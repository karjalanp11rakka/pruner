#include <boardHash.hpp>
#include <board.hpp>

BoardHash::BoardHash(const Board& board)
   : m_hash(0)
{
   for(std::size_t i {}; i < 64; ++i)
   {
      auto piece = board[i];
      if(piece.getPiece() != Piece::none)
         togglePiece(i, piece);
   }
   setState(board.getGameState());
}
BoardHash::operator Hash() const
{
   return m_hash;
}
void BoardHash::togglePiece(std::size_t index, Piece piece)
{
   static auto& squareTable = m_keys.getSquareTable();
   m_hash ^= squareTable[index][piece];
}
void BoardHash::setState(GameState state, GameState previousState)
{
   static auto& stateFlagsTable = m_keys.getStateFlagsTable();
   static auto& enPassantTargetTable = m_keys.getEnPassantTargetTable();
   if(previousState != INVALID_GAME_STATE)
   {
      m_hash ^= stateFlagsTable[previousState.flags];
      if(previousState.enPassantTarget != INVALID_INDEX)
      {
         std::size_t enPassantFile = previousState.enPassantTarget & 7;
         m_hash ^= enPassantTargetTable[enPassantFile];
      }
   }
   m_hash ^= stateFlagsTable[state.flags];
   if(state.enPassantTarget != INVALID_INDEX)
   {
      std::size_t enPassantFile = state.enPassantTarget & 7;
      m_hash ^= enPassantTargetTable[enPassantFile];
   }
}