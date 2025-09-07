#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <string>
#include <format>

#include <board.hpp>
#include <wordIterator.hpp>

Piece Board::operator[](std::size_t index) const
{
   return m_pieces[index];
}
bool Board::init(std::string_view moves)
{
   m_state = {.flags = GameState::WHITE_CASTLE_Q
      | GameState::WHITE_TO_MOVE | GameState::WHITE_CASTLE_K
      | GameState::BLACK_CASTLE_K | GameState::BLACK_CASTLE_Q,
      .enPassantTarget = INVALID_INDEX};
   using enum Piece::Color;
   using enum Piece::Type;
   //empty squares
   std::fill_n(m_pieces.begin() + 16, 32, Piece {none});   
   //pawns
   std::fill_n(m_pieces.begin() + 8, 8, Piece {pawn, black});
   std::fill_n(m_pieces.begin() + 48, 8, Piece {pawn, white});
   //rooks
   m_pieces[0] = m_pieces[7] = {rook, black};
   m_pieces[56] = m_pieces[63] = {rook, white};
   //knights
   m_pieces[1] = m_pieces[6] = {knight, black};
   m_pieces[57] = m_pieces[62] = {knight, white};
   //bishops
   m_pieces[2] = m_pieces[5] = {bishop, black};
   m_pieces[58] = m_pieces[61] = {bishop, white};
   //queens
   m_pieces[3] = {queen, black};
   m_pieces[59] = {queen, white};
   //kings
   m_pieces[4] = {king, black};
   m_pieces[60] = {king, white};
   generateBitboards();
   m_boardHash = {*this};
   if(!makeMoves(moves)) return false;
   return true;
}
bool Board::initFEN(std::string_view fenMoves)
{
   std::size_t squareIndex {}, infoStartIndex {};
   for(std::size_t i {}; i < fenMoves.size(); ++i)
   {
      using enum Piece::Color;
      using enum Piece::Type;
      bool finished {};
      switch(fenMoves[i])
      {
      case '/':
         continue;
      case 'p':
         m_pieces[squareIndex++] = {pawn, black};
         break;
      case 'P':
         m_pieces[squareIndex++] = {pawn, white};
         break;
      case 'r':
         m_pieces[squareIndex++] = {rook, black};
         break;
      case 'R':
         m_pieces[squareIndex++] = {rook, white};
         break;
      case 'n':
         m_pieces[squareIndex++] = {knight, black};
         break;
      case 'N':
         m_pieces[squareIndex++] = {knight, white};
         break;
      case 'b':
         m_pieces[squareIndex++] = {bishop, black};
         break;
      case 'B':
         m_pieces[squareIndex++] = {bishop, white};
         break;
      case 'q':
         m_pieces[squareIndex++] = {queen, black};
         break;
      case 'Q':
         m_pieces[squareIndex++] = {queen, white};
         break;
      case 'k':
         m_pieces[squareIndex++] = {king, black};
         break;
      case 'K':
         m_pieces[squareIndex++] = {king, white};
         break;
      case ' ':
         finished = true;
         break;
      default:
         std::size_t emptySquares = fenMoves[i] - '0';
         if(emptySquares > 8 || emptySquares < 1)
            return false;
         std::fill_n(m_pieces.begin() + squareIndex, emptySquares,
            Piece {none});
         squareIndex += emptySquares;
         break;
      }
      if(finished)
      {
         infoStartIndex = i + 1;
         break;
      }
   }
   std::string_view info = fenMoves.substr(infoStartIndex);
   WordIterator wordIterator(info);
   if(!wordIterator.next()) return false;
   //turn
   auto word = wordIterator.getWord();
   if(word == "w") m_state.flags |= GameState::WHITE_TO_MOVE;
   else if(word == "b") m_state.flags &= ~GameState::WHITE_TO_MOVE;
   else return false; 
   if(!wordIterator.next()) return false;
   //castling
   m_state.flags &= ~GameState::WHITE_CASTLE_K;
   m_state.flags &= ~GameState::WHITE_CASTLE_Q;
   m_state.flags &= ~GameState::BLACK_CASTLE_K;
   m_state.flags &= ~GameState::BLACK_CASTLE_Q;
   word = wordIterator.getWord();
   if(word != "-")
   {
      for(char c : word)
      {
         switch(c)
         {
         case 'K':
            m_state.flags |= GameState::WHITE_CASTLE_K;
            break;
         case 'Q':
            m_state.flags |= GameState::WHITE_CASTLE_Q;
            break;
         case 'k':
            m_state.flags |= GameState::BLACK_CASTLE_K;
            break;
         case 'q':
            m_state.flags |= GameState::BLACK_CASTLE_Q;
            break;
         default:
            return false;
         }
      }
   }
   if(!wordIterator.next()) return false;
   //en passant target
   word = wordIterator.getWord();
   auto enPassantTarget = algebraicToIndex(word);
   m_state.enPassantTarget = enPassantTarget;
   if(!wordIterator.next()) return false;
   //half move clock
   word = wordIterator.getWord();
   m_state.halfMoveClock = std::stoi(std::string(word));
   if(!wordIterator.next()) return false;
   //moves count
   word = wordIterator.getWord();
   // m_movesCount = std::stoi(std::string(word));
   wordIterator.next();

   std::string_view moves = wordIterator.getRest();
   generateBitboards();
   m_boardHash = {*this};
   if(!makeMoves(moves)) return false;
   return true;
}
GameState Board::getGameState() const
{
   return m_state;
}
const Board::Bitboards& Board::getBitboards() const
{
   return m_bitboards;
}
BoardHash::Hash Board::getHash() const
{
   return m_boardHash;
}
Board::Move Board::getLatestMove() const
{
   if(m_moveRecords.empty()) return INVALID_MOVE;
   MoveRecord moveRecord = m_moveRecords.back();
   return {moveRecord.from, moveRecord.to,
      (moveRecord.flags & MoveRecord::PROMOTION_MASK)
      ? m_pieces[moveRecord.to].getPiece() : Piece::none};
}
void Board::makeMove(Move move)
{
   using enum Piece::Color;
   using enum Piece::Type;
   Piece& fromPiece = m_pieces[move.from];
   Piece::Type fromType = fromPiece.getPiece(),
      toType = m_pieces[move.to].getPiece();
   auto fromPieceColor = fromPiece.getColor();
   bool resetHalfMoveClock {}, enPassantTargetSet {};
   GameState newGameState = m_state;
   BoardHash::Hash lastHash = m_boardHash.m_hash;
   //castling (no 960 support)
   if(move.from == 0 || move.to == 0)
      newGameState.flags &= ~GameState::BLACK_CASTLE_Q;
   if(move.from == 7 || move.to == 7)
      newGameState.flags &= ~GameState::BLACK_CASTLE_K;
   if(move.from == 56 || move.to == 56)
      newGameState.flags &= ~GameState::WHITE_CASTLE_Q;
   if(move.from == 63 || move.to == 63)
      newGameState.flags &= ~GameState::WHITE_CASTLE_K;
   else if(fromType == king)
   {
      if(move.from == 4)
      {
         newGameState.flags &= ~GameState::BLACK_CASTLE_K;
         newGameState.flags &= ~GameState::BLACK_CASTLE_Q;
         if(move.to == 6)
         {
            setPiece(5, {rook, black});
            setPiece(7, {none});
         }
         else if(move.to == 2)
         {
            setPiece(3, {rook, black});
            setPiece(0, {none});
         }
      }
      else if(move.from == 60)
      {
         newGameState.flags &= ~GameState::WHITE_CASTLE_K;
         newGameState.flags &= ~GameState::WHITE_CASTLE_Q;
         if(move.to == 62)
         {
            setPiece(61, {rook, white});
            setPiece(63, {none});
         }
         else if(move.to == 58)
         {
            setPiece(59, {rook, white});
            setPiece(56, {none});
         }
      }
   }
   //en passant
   else if(fromType == pawn)
   {
      resetHalfMoveClock = true;
      if(std::abs(static_cast<int>(move.from) - static_cast<int>(move.to))
         == 16)
      {
         newGameState.enPassantTarget = (move.from + move.to) / 2;
         enPassantTargetSet = true;
      }
      else if(m_state.enPassantTarget == move.to)
         setPiece(move.to + (fromPieceColor == white ? 8 : -8), {none});
   }
   if(toType != none) resetHalfMoveClock = true;
   setPiece(move.to, {move.promote == none ? fromType : move.promote, 
      fromPieceColor});
   setPiece(move.from, {none});

   MoveRecord::Flags moveRecordFlags = toType;
   if(move.promote != none) moveRecordFlags |= MoveRecord::PROMOTION_MASK;

   m_moveRecords.emplace_back(m_state, move.from, move.to, moveRecordFlags,
      lastHash);

   newGameState.flags ^= GameState::WHITE_TO_MOVE;
   if(!enPassantTargetSet) newGameState.enPassantTarget = INVALID_INDEX;
   if(resetHalfMoveClock) newGameState.halfMoveClock = 0;
   else ++newGameState.halfMoveClock;

   m_boardHash.setState(newGameState, m_state);
   m_state = newGameState;
}
void Board::makeNullMove()
{
   GameState newGameState = m_state;
   BoardHash::Hash lastHash = m_boardHash.m_hash;
   newGameState.halfMoveClock = 0;
   newGameState.enPassantTarget = INVALID_INDEX;
   newGameState.flags ^= GameState::WHITE_TO_MOVE;
   m_moveRecords.emplace_back(m_state, INVALID_INDEX, INVALID_INDEX, 0,
      lastHash);
   m_boardHash.setState(newGameState, m_state);
   m_state = newGameState;
}
void Board::unmakeMove()
{
   MoveRecord moveRecord = m_moveRecords.back();
   if(moveRecord.from != INVALID_INDEX)//null move
   {
      bool revertBlack = m_state.flags & GameState::WHITE_TO_MOVE;
      Piece& toPiece = m_pieces[moveRecord.to];
      auto toType = toPiece.getPiece();
      using enum Piece::Color;
      using enum Piece::Type;
      //castling
      if((moveRecord.from == 4 || moveRecord.from == 60) && toType == king)
      {
         if((moveRecord.to == 6 || moveRecord.to == 62))
         {
            setPiece(moveRecord.to + 1, {rook, revertBlack ? black : white});
            setPiece(moveRecord.to - 1, {none});
         }
         else if(moveRecord.to == 2 || moveRecord.to == 58)
         {
            setPiece(moveRecord.to - 2, {rook, revertBlack ? black : white});
            setPiece(moveRecord.to + 1, {none});
         }
      }
      //en passant 
      else if(moveRecord.lastState.enPassantTarget == moveRecord.to
         && toType == pawn)
      {
         if(revertBlack) setPiece(moveRecord.to - 8, {pawn, white});
         else setPiece(moveRecord.to + 8, {pawn, black});
      }
      //promotion
      if(moveRecord.flags & MoveRecord::PROMOTION_MASK)
         setPiece(moveRecord.from, {pawn, revertBlack ? black : white});
      //move piece from moveRecord.to to moveRecord.from
      else setPiece(moveRecord.from, toPiece);
      setPiece(moveRecord.to, {static_cast<Piece::Type>(moveRecord.flags
         & MoveRecord::CAPTURED_PIECE_MASK), revertBlack ? white : black});  
   }   
   m_boardHash.setState(moveRecord.lastState, m_state);
   m_state = moveRecord.lastState;
   m_moveRecords.pop_back();
}
bool Board::isDraw() const
{
   if(m_state.halfMoveClock >= 8)
   {
      //50 move rule
      if(m_state.halfMoveClock >= 100) return true;
      if(!m_moveRecords.empty())
      {
         //repetition
         int positionCounter = 1;
         int positionsLeft = m_state.halfMoveClock - 1;
         auto it = m_moveRecords.rbegin() + 1;
         while(it != m_moveRecords.rend() && positionsLeft > 0)
         {
            if(it->lastHash == m_boardHash.m_hash)
            {
               ++positionCounter;
               if(positionCounter == 3) return true;
            }
            --positionsLeft;
            ++it;
         }
      }
   }
   return false;
}
std::string Board::indexToAlgebraic(std::size_t index)
{
   char file = 'a' + (index & 7),
      rank = '8' - index / 8;
   return std::format("{}{}", file, rank);
}
std::size_t Board::algebraicToIndex(std::string_view algebraic)
{
   if(algebraic.size() < 2) return INVALID_INDEX;
   std::size_t file = std::tolower(algebraic[0]) - 'a';
   if(file > 7) return INVALID_INDEX;
   std::size_t rank = '8' - algebraic[1];
   if(rank > 7) return INVALID_INDEX;
   return file + rank * 8;
}
void Board::generateBitboards()
{
   m_bitboards = {};
   for(int i {}; i < 64; ++i)
   {
      Piece piece = m_pieces[i];
      if(piece.getPiece() == Piece::none) continue;
      m_bitboards.togglePiece(i, piece);
   }
}
bool Board::makeMoves(std::string_view moves)
{
   WordIterator wordIterator(moves);
   while(wordIterator.next())
   {
      Move move {};
      auto word = wordIterator.getWord();
      using enum Piece::Type;
      if(word.size() == 5)//has promotion
      {
         switch(word.back())
         {
         case 'r':
            move.promote = rook;
            break;
         case 'n':
            move.promote = knight;
            break;
         case 'b':
            move.promote = bishop;
            break;
         case 'q':
            move.promote = queen;
            break;
         default:
            break;
         }
      }
      move.from = algebraicToIndex(word.substr(0, 2));
      move.to = algebraicToIndex(word.substr(2, 2));
      if(move.from == INVALID_INDEX || move.to == INVALID_INDEX)
         return false;
      makeMove(move);
   }
   return true;
}
void Board::setPiece(std::size_t index, Piece newPiece = {})
{
   Piece& piece = m_pieces[index];
   if(piece.getPiece() != Piece::none)
   {
      m_bitboards.togglePiece(index, piece);
      m_boardHash.togglePiece(index, piece);
   }
   if(newPiece.getPiece() != Piece::none)
   {
      m_bitboards.togglePiece(index, newPiece);
      m_boardHash.togglePiece(index, newPiece);
   }
   piece = newPiece;
}
#ifndef NDEBUG
#include <print>
#include <iostream>
void Board::printBoard() const
{
   if(m_state.flags & GameState::WHITE_TO_MOVE)
      std::println("white to move");
   else std::println("black to move");
   std::println("{}{}{}{}", 
      (m_state.flags & GameState::WHITE_CASTLE_K) ? "K" : "",
      (m_state.flags & GameState::WHITE_CASTLE_Q) ? "Q" : "",
      (m_state.flags & GameState::BLACK_CASTLE_K) ? "k" : "",
      (m_state.flags & GameState::BLACK_CASTLE_Q) ? "q" : "");
   if(m_state.enPassantTarget != INVALID_INDEX)
      std::println("{}", m_state.enPassantTarget);
   else std::println("-");
   for(std::size_t i {}; i < 64; ++i)
   {
      Piece piece = m_pieces[i];
      std::print(" {} ", piece.getColor() == Piece::white ?
         (char)std::toupper(pieceToChar(piece.getPiece()))
         : (char)pieceToChar(piece.getPiece()));  
      if((i & 7) == 7) std::println("");
   }
   std::cout << std::endl;
}
void Board::printBitboard(Bitboard bitboard)
{
   for(int i {}; i < 8; ++i)
   {
      for(int j {}; j < 8; ++j)
         std::print(" {} ", (bitboard & (1ULL << (j + i * 8))) ? "1" : "0");
      std::println("");
   }
   std::cout << std::endl;
}
#endif