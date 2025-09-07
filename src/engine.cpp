#include <algorithm>
#include <cstdlib>
#include <utility>
#include <cmath>

#include <engine.hpp>
#include <uciManager.hpp>

Engine::Line::Line(int capacity)
   : m_capacity(capacity)
{
   m_moves.reserve(capacity);
}
Engine::Line::Line(Board::Move move, const Line& line)
   : Line(line.size() + 1)
{
   m_moves.push_back(move);
   m_moves.insert(m_moves.end(), line.m_moves.begin(), line.m_moves.end());
}
Board::Move Engine::Line::operator[](std::size_t index) const
{
   return m_moves[index];
}
std::size_t Engine::Line::size() const
{
   return m_moves.size();
}
Engine::Engine(Board& board)
   : m_board(board), m_moveGenerator(board),
   m_evaluator(board, m_moveGenerator)
{
   for(auto& killerMoves : m_killerMovesArray)
      killerMoves = {INVALID_MOVE, INVALID_MOVE};
}
void Engine::reset()
{
   m_transpositionTable.reset();
}
Board::Move Engine::go(std::stop_token stopToken,
   SearchSettings searchSettings)
{
   m_nodeCounter = 0;
   m_maxNodes = searchSettings.maxNodes;
   m_maxSearchTime = searchSettings.maxSearchTime;
   m_searchStartTime = std::chrono::steady_clock::now();
   Board::Move move {};
   bool mateFound {};
   static ibv::Score WINDOW_SIZE = 40_cp * 4;
   ibv::Score alpha = ibv::MIN, beta = ibv::MAX;
   for(int depth = 1; searchSettings.infinite
      || (depth <= searchSettings.depth && !mateFound); ++depth)
   {
      m_initialDepth = depth;
      Line currentLine = {depth};
      auto score = search(stopToken, depth, currentLine, alpha, beta);
      if(score == ABORT_SEARCH_SCORE) break;
      if(ibv::getType(score) != ibv::Type::exact)
      {
         //disable aspiration window
         score = search(stopToken, depth, currentLine);
         if(score == ABORT_SEARCH_SCORE) break;
      }
      alpha = score - WINDOW_SIZE, beta = score + WINDOW_SIZE;
      if(currentLine.size()) move = currentLine[0];
      auto duration = std::chrono::steady_clock::now() - m_searchStartTime;
      auto durationMilliseconds = std::chrono::duration_cast<
         std::chrono::milliseconds>(duration).count();
      auto durationSeconds = std::chrono::duration_cast<
         std::chrono::seconds>(duration).count();
      UCIManager::Info info {.depth = depth, .line = &currentLine,
         .nodes = m_nodeCounter, .time = durationMilliseconds};
      if(durationSeconds > 0)
         info.nodesPerSecondSearched = m_nodeCounter / durationSeconds;
      if(score >= ibv::MATE_CUTOFF)
      {
         info.mate = (ibv::MATE - score) / 4;
         mateFound = true;
      }
      else if(score <= -ibv::MATE_CUTOFF)
      {
         info.mate = (-ibv::MATE - score) / 4;
         mateFound = true;
      }
      else info.score = score / 4;
      UCIManager::sendInfo(info);
   }
   return move;
}
void Engine::setDebug(bool on)
{
   m_debug = on;
}
template<bool PV>
ibv::Score Engine::search(std::stop_token stopToken, int depth,
   Line& line, ibv::Score alpha, ibv::Score beta, bool nullMove)
{
   static constexpr int STOP_CHECK_NODE_INTERVAL = 1024;
   ++m_nodeCounter;
   if(m_nodeCounter == m_maxNodes
      || (((m_nodeCounter & (STOP_CHECK_NODE_INTERVAL - 1)) == 0)
      && shouldStop(stopToken)))
      return ABORT_SEARCH_SCORE;

   auto currentHash = m_board.getHash();
   auto& transpositionTableEntry = m_transpositionTable[currentHash];
   bool transpositionTableHasData = {};
   if(transpositionTableEntry.hash == currentHash)
   {
      transpositionTableHasData = true;
      if(transpositionTableEntry.depth >= depth)
      {
         ibv::Score score;
         if(m_moveGenerator.moveIsDraw(transpositionTableEntry.move))
            score = 0;
         else score = transpositionTableEntry.score;
         ibv::Type type = ibv::getType(score);
         switch(type)
         {
            using enum ibv::Type;
         case exact:
            break;
            // if(drawFound) break;
            // line = {transpositionTableEntry.move};
            // return score;
         case lowerBound:
            if(score >= beta)
            {
               line = {transpositionTableEntry.move};
               return score;
            }
            break;
         case upperBound:
            if(score <= alpha)
            {
               line = {transpositionTableEntry.move};
               return score;
            }
            break;
         }
      }
   }
   auto state = m_board.getGameState();
   bool inCheck = m_moveGenerator.isCheck(state.flags
      & GameState::WHITE_TO_MOVE);
   static constexpr int NULL_MOVE_PRUNING_DEPTH_REDUCTION = 3;
   //null move pruning
   if(!nullMove && depth < m_initialDepth
      && depth > NULL_MOVE_PRUNING_DEPTH_REDUCTION + 1
      && !m_evaluator.possibleZugzwang()
      && !inCheck
      && ((transpositionTableHasData
      && ibv::forceExact(transpositionTableEntry.score) >= beta)
      || m_evaluator.evaluate() >= beta))
   {
      m_moveGenerator.makeNullMove();
      int searchDepth = depth - NULL_MOVE_PRUNING_DEPTH_REDUCTION;
      Line searchLine = {searchDepth};
      auto evaluation = search(stopToken, searchDepth, searchLine, -beta,
         -beta + 4, true/*null move*/);
      m_moveGenerator.unmakeMove();
      if(evaluation == ABORT_SEARCH_SCORE) return ABORT_SEARCH_SCORE;
      evaluation = -evaluation;
      if(ibv::forceExact(evaluation) >= beta)
         return ibv::forceLowerBound(evaluation);
   }
   bool saveResult = true;
   MoveMaker::OrderingData moveOrderingData
   {
      .state = state,
      .principalVariation = line.size() ? line[0] : INVALID_MOVE,
      .hashMove = transpositionTableHasData
         ? transpositionTableEntry.move : INVALID_MOVE,
      .lastMove = m_board.getLatestMove(),
      .historyHeuristicTable = m_historyHeuristicTable,
      .countermoveHeuristicTable = m_countermoveHeuristicTable
   };
   //internal iterative deepening
   static constexpr int MIN_INTERNAL_ITERATIVE_DEEPENING_DEPTH = 6;
   if(PV && depth >= MIN_INTERNAL_ITERATIVE_DEEPENING_DEPTH
      && moveOrderingData.principalVariation == INVALID_MOVE
      && moveOrderingData.hashMove == INVALID_MOVE)
   {
      int searchDepth = depth / 2;
      Line searchLine(searchDepth);
      auto searchScore = search(stopToken, searchDepth, searchLine, alpha,
         beta);
      if(searchScore == ABORT_SEARCH_SCORE) return ABORT_SEARCH_SCORE;
      moveOrderingData.principalVariation = searchLine[0];
   }
   MoveMaker::OrderingData::KillerMoves* killerMoves = (!nullMove
      && depth < static_cast<int>(KILLER_MOVES_ARRAY_SIZE))
      ? &m_killerMovesArray[depth] : nullptr;
   if(killerMoves) moveOrderingData.killerMoves = *killerMoves;
   auto moveMaker = m_moveGenerator.generate(std::move(moveOrderingData));
   auto bestScore = ibv::MIN, exactBestScore = bestScore;
   Board::Move bestMove;
   auto alphaOriginal = alpha;
   Board::Move currentMove;
   bool isQuiet {};
   if(depth == 0 && inCheck) depth = 1;//avoid quiescence when in check
   Line currentLine(depth);
   int moveIndex {};
   std::vector<Board::Move> quietMoves;
   while(moveMaker.makeMove(currentMove, &isQuiet))
   {
      ++moveIndex;
      if(depth == 0)//only check whether there is a move
      {
         m_moveGenerator.unmakeMove();
         break;
      }
      ibv::Score currentScore, exactCurrentScore;
      bool isDraw = m_board.isDraw(),
         moveIsCheck = m_moveGenerator.isCheck((state.flags
            & GameState::WHITE_TO_MOVE) == 0);
      if(isDraw) currentScore = exactCurrentScore = 0;
      else
      {
         static constexpr std::array<int, 4> FUTILITY_DEPTH_PRUNING_MARGIN
            = {0,/*depth 1, 2, ...*/100_cp, 250_cp, 450_cp};
         //futility pruning
         if(depth < static_cast<int>(FUTILITY_DEPTH_PRUNING_MARGIN.size())
            && isQuiet && !inCheck && !moveIsCheck
            && std::abs(alpha) < ibv::MATE_CUTOFF
            && (-m_evaluator.evaluate() + FUTILITY_DEPTH_PRUNING_MARGIN[depth] 
            * 4) <= alpha)
         {
            m_moveGenerator.unmakeMove();
            continue;
         }
         if(moveIndex == 1)
         {
            currentScore = search<PV>(stopToken, depth - 1,
               currentLine, -beta, -alpha, nullMove);
            if(currentScore == ABORT_SEARCH_SCORE) return ABORT_SEARCH_SCORE;
            currentScore = -currentScore;
            exactCurrentScore = ibv::forceExact(currentScore);
         }
         else
         {
            bool lateMoveReduction {};
            //late move reductions
            int searchDepth;
            int depthIn = m_initialDepth - depth;
            static constexpr int LATE_MOVE_REDUCTION_DEPTH_INCREASE_MOVES = 8,
               LATE_MOVE_REDUCTION_DEPTH_INCREASE_DEPTH = 4;
            if(!PV && isQuiet && !inCheck && !moveIsCheck
               && moveIndex >= LATE_MOVE_REDUCTION_DEPTH_INCREASE_MOVES
               && depthIn >= LATE_MOVE_REDUCTION_DEPTH_INCREASE_DEPTH)
            {
               searchDepth = std::max(0, depth - 1 
                  - depthIn / LATE_MOVE_REDUCTION_DEPTH_INCREASE_DEPTH
                  - (moveIndex - LATE_MOVE_REDUCTION_DEPTH_INCREASE_MOVES)
                  / LATE_MOVE_REDUCTION_DEPTH_INCREASE_MOVES);
               lateMoveReduction = true;
            }
            else searchDepth = depth - 1;
            currentScore = search<false>(stopToken, searchDepth, currentLine,
               -alpha - 4, -alpha, nullMove);
            if(currentScore == ABORT_SEARCH_SCORE) return ABORT_SEARCH_SCORE;
            currentScore = -currentScore;
      
            exactCurrentScore = ibv::forceExact(currentScore);
            if((PV || lateMoveReduction) && exactCurrentScore > alpha)
            {
               currentScore = search(stopToken, depth - 1, currentLine, -beta,
                  -alpha, nullMove);
               if(currentScore == ABORT_SEARCH_SCORE)
                  return ABORT_SEARCH_SCORE;
               currentScore = -currentScore;
               exactCurrentScore = ibv::forceExact(currentScore);
            }
         }
      }
      m_moveGenerator.unmakeMove();
      if(exactCurrentScore > alpha)
      {
         alpha = exactCurrentScore;
         line = {currentMove, currentLine};
      }
      if(exactCurrentScore > exactBestScore)
      {
         bestMove = currentMove;
         bestScore = currentScore;
         exactBestScore = exactCurrentScore;
         /*the same position can occur in a different situation where it might
         not be a draw*/
         if(isDraw || std::abs(exactCurrentScore) >= ibv::MATE_CUTOFF)
            saveResult = false;
         else saveResult = true;

         if(exactCurrentScore >= beta)
         {
            if(isQuiet)
            {
               int lineDepth = m_initialDepth - depth + 1;
               m_historyHeuristicTable[state.flags & GameState::WHITE_TO_MOVE]
                  [currentMove.from][currentMove.to] += lineDepth * lineDepth;

               if(killerMoves)
               {
                  auto& moves = *killerMoves;
                  if(moves[0] != currentMove && moves[1] != currentMove)
                  {
                     moves[1] = moves[0];
                     moves[0] = currentMove;
                  }
               }
               auto lastMove = m_board.getLatestMove();
               if(lastMove != INVALID_MOVE)//null move for null move pruning
                  m_countermoveHeuristicTable[(state.flags
                     & GameState::WHITE_TO_MOVE) == 0][lastMove.from][
                     lastMove.to] = currentMove;
            }
            break;
         }
      }
   }
   if(!moveIndex) return evaluateNoMoves(depth);
   if(depth == 0) return quiescenceSearch(alpha, beta);
   if(exactBestScore <= alphaOriginal)
   {
      saveResult = false;
      bestScore = ibv::forceUpperBound(bestScore);
   }
   else if(exactBestScore >= beta)
      bestScore = ibv::forceLowerBound(bestScore);
   if(saveResult)
      transpositionTableEntry = {.hash = currentHash,
         .depth = static_cast<std::uint8_t>(std::min(depth,
         static_cast<int>(std::numeric_limits<std::uint8_t>::max()))),
         .score = bestScore, .move = bestMove};
   return bestScore; 
}
ibv::Score Engine::quiescenceSearch(ibv::Score alpha, ibv::Score beta)
{
   ibv::Score bestScore = m_evaluator.evaluate(),
      exactBestCore = bestScore;
   if(exactBestCore >= beta) return ibv::forceLowerBound(bestScore);
   if(exactBestCore > alpha) alpha = exactBestCore;
   auto moveMaker = m_moveGenerator.generateCaptures();
   Board::Move currentMove;
   while(moveMaker.makeMove(currentMove))
   {
      ibv::Score currentScore = -quiescenceSearch(-beta, -alpha);
      ibv::Score exactCurrentScore = ibv::forceExact(currentScore);
      m_moveGenerator.unmakeMove();
      if(exactCurrentScore > exactBestCore)
      {
         bestScore = currentScore;
         exactBestCore = exactCurrentScore;
         if(exactBestCore >= beta)
         {
            bestScore = ibv::forceLowerBound(bestScore);
            break;
         }
      }
      if(alpha < exactCurrentScore) alpha = exactCurrentScore;
   }
   return bestScore;
}
ibv::Score Engine::evaluateNoMoves(int depth) const
{
   bool whiteToMove = m_board.getGameState().flags & GameState::WHITE_TO_MOVE;
   if(m_moveGenerator.isCheck(whiteToMove))
      return -(ibv::MATE - ((m_initialDepth - depth + 1) / 2) * 4);
   return 0;
}
bool Engine::shouldStop(std::stop_token stopToken) const
{
   if(stopToken.stop_requested()
      || std::chrono::steady_clock::now() - m_searchStartTime
      > m_maxSearchTime)
         return true;
   return false;
}