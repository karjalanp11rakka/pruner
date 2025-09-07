#include <utility>

#include <moveMaker.hpp>
#include <moveGenerator.hpp>
#include <evaluator.hpp>

bool MoveMakerBase::makeMove(Board::Move& move, bool* isQuiet)
{
   if(m_moveEntriesIterator == m_moveEntries.end())
      return false;
   auto iterator = m_moveEntriesIterator;
   auto bestMoveTterator = m_moveEntriesIterator;
   for(; iterator != m_moveEntries.end(); ++iterator)
      if(iterator->score > bestMoveTterator->score)
         bestMoveTterator = iterator;
   if(bestMoveTterator != m_moveEntriesIterator)
      std::swap(*m_moveEntriesIterator, *bestMoveTterator);
   auto& currentMoveEntry = *m_moveEntriesIterator;
   ++m_moveEntriesIterator;

   m_generator.m_board.makeMove(currentMoveEntry.move);
   bool whiteToMove = m_generator.m_board.getGameState().flags
      & GameState::WHITE_TO_MOVE;
   //king is threatened, illegal move
   if(m_generator.isCheck(!whiteToMove))
   {
      currentMoveEntry.move = INVALID_MOVE;
      m_generator.m_board.unmakeMove();
      return makeMove(move, isQuiet);//try the next move
   }
   move = currentMoveEntry.move;
   if(isQuiet) *isQuiet = currentMoveEntry.isQuiet;
   return true;
}
MoveMakerBase::MoveMakerBase(MoveGenerator& generator)
   : m_generator(generator)
{
   m_moveEntries.reserve(MAX_MOVES_COUNT);
}
void MoveMakerBase::addPromoteMoveEntry(MoveEntry moveEntry)
{
   static constexpr std::array<Piece::Type, 4> PROMOTE_PIECE
      = {Piece::queen, Piece::rook, Piece::bishop, Piece::knight};
   for(auto promote : PROMOTE_PIECE)
   {
      moveEntry.move.promote = promote;
      auto pieceValue = Evaluator::getPieceTypeValue(promote);
      MoveEntry::Score oldScore = moveEntry.score;
      if(promote == Piece::queen) moveEntry.score += pieceValue;
      //other promotions are likely bad moves
      else moveEntry.score -= pieceValue;
      m_moveEntries.push_back(moveEntry);
      moveEntry.score = oldScore;
   }
}
MoveMakerBase::MoveEntry::Score MoveMakerBase::getCaptureScore(
   Piece::Type type, Piece::Type capture)
{
   //https://www.chessprogramming.org/MVV-LVA
   MoveEntry::Score score = Evaluator::getPieceTypeValue(capture) * 10
      - Evaluator::getPieceTypeValue(type);     
   return score;
}
MoveMaker::MoveMaker(MoveGenerator& generator,
   OrderingData&& orderingData)
   : MoveMakerBase(generator), m_orderingData(std::move(orderingData)) {}
void MoveMaker::addMoveEntry(Board::Move move, bool promote, bool enPassant)
{
   MoveEntry::Score score {};
   Piece::Type capture = enPassant ? Piece::pawn
      : m_generator.m_board[move.to].getPiece();
   bool isQuiet = capture == Piece::none;
   if(move == m_orderingData.principalVariation) score = MoveEntry::MAX_SCORE;
   else if(move == m_orderingData.hashMove) score = MoveEntry::MAX_SCORE / 2;
   else
   {
      //captures
      if(!isQuiet)
      {
         if(move.to == m_orderingData.lastMove.to)
            score = MoveEntry::MAX_SCORE / 3;
         else
         {
            MoveEntry::Score captureScore
               = getCaptureScore(m_generator.m_board[move.from].getPiece(),
               capture);
            score = MoveEntry::MAX_SCORE / 4 + captureScore;
         }
      }
      //killer move bonus
      if(move == m_orderingData.killerMoves[0]
         || move == m_orderingData.killerMoves[1])
         score += MoveEntry::MAX_SCORE / 5;
      //heuristic history bonus
      score += m_orderingData.historyHeuristicTable[m_orderingData.state.flags
         & GameState::WHITE_TO_MOVE][move.from][move.to];
      //countermove heuristic
      //better than some heuristic moves
      static constexpr MoveEntry::Score COUNTERMOVE_BONUS = 10;
      if(m_orderingData.lastMove != INVALID_MOVE)
         if(m_orderingData.countermoveHeuristicTable[(
            m_orderingData.state.flags & GameState::WHITE_TO_MOVE) == 0][
            m_orderingData.lastMove.from][m_orderingData.lastMove.to] == move)
            score += COUNTERMOVE_BONUS;
   }
   if(promote) addPromoteMoveEntry({move, score, isQuiet});
   else m_moveEntries.emplace_back(move, score, isQuiet);
}
//only captures generation
void CaptureMoveMaker::addMoveEntry(Board::Move move, bool promote,
   bool enPassant)
{
   auto capture = enPassant ? Piece::pawn
      : m_generator.m_board[move.to].getPiece();
   bool isQuiet = capture == Piece::none;
   if(isQuiet) return;
   MoveEntry::Score score = getCaptureScore(
      m_generator.m_board[move.from].getPiece(), capture);
   if(promote) addPromoteMoveEntry({move, score});
   else m_moveEntries.emplace_back(move, score);
}