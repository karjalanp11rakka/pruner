#include <utility>
#include <bit>
#include <cstdlib>
#include <iostream>

#include <boardHashKeys.hpp>
#include <moveGenerator.hpp>
#include <engine.hpp>

MoveGenerator::MoveGenerator(Board& board)
   : m_board(board) {}
MoveMaker MoveGenerator::generate(MoveMaker::OrderingData&& orderingData)
{
   MoveMaker maker(*this, std::move(orderingData));
   generate(maker);
   return maker;
}
void MoveGenerator::unmakeMove()
{
   m_board.unmakeMove();
}
void MoveGenerator::makeNullMove()
{
   m_board.makeNullMove();
}
CaptureMoveMaker MoveGenerator::generateCaptures()
{
   CaptureMoveMaker maker(*this);
   generate(maker);
   return maker;
}
bool MoveGenerator::isCheck(bool whiteToMove) const
{
   static auto& bitboards = m_board.getBitboards();
   Board::Bitboard kingBitboard
      = bitboards.getPieceBoard(Piece(Piece::king,
      whiteToMove ? Piece::white : Piece::black));
   return isThreatened(std::countr_zero(kingBitboard), whiteToMove
      ? Piece::white : Piece::black);
}
bool MoveGenerator::moveIsDraw(Board::Move move)
{
   m_board.makeMove(move);
   bool isDraw = m_board.isDraw();
   m_board.unmakeMove();
   return isDraw;
}
//generate movement tables for some pieces at compile time
enum class MovementTableType
{
   knight,
   king,
   pawnAttackWhite,
   pawnAttackBlack
};
template<MovementTableType T>
static constexpr Board::Bitboard generateMoves(std::size_t squareIndex)
{
   Board::Bitboard moves {};
   int rank = squareIndex / 8;
   int file = squareIndex & 7;
   auto testPosition = [&](int rankOffset, int fileOffset)
   {
      int newRank = rank + rankOffset;
      int newFile = file + fileOffset;
      if(newRank < 8 && newRank >= 0 && newFile < 8 && newFile >= 0)
         moves |= 1ULL << (newFile + newRank * 8);
   };
   using enum MovementTableType;
   if constexpr(T == knight)
   {
      testPosition(1, 2);
      testPosition(-1, 2);
      testPosition(1, -2);
      testPosition(-1, -2);
      testPosition(2, 1);
      testPosition(-2, 1);
      testPosition(2, -1);
      testPosition(-2, -1);
   }
   else if constexpr(T == king)
   {
      testPosition(1, 0);
      testPosition(-1, 0);
      testPosition(0, 1);
      testPosition(0, -1);
      testPosition(1, 1);
      testPosition(-1, 1);
      testPosition(1, -1);
      testPosition(-1, -1);
   }
   else if constexpr(T == pawnAttackWhite)
   {
      testPosition(-1, -1);
      testPosition(-1, 1);
   }
   else if constexpr(T == pawnAttackBlack)
   {
      testPosition(1, -1);
      testPosition(1, 1);
   }
   return moves;
}
template<MovementTableType T>
static constexpr auto generateMovementTable()
{
   std::array<Board::Bitboard, 64> table {};
   for(std::size_t i {}; i < 64; ++i)
      table[i] = generateMoves<T>(i);
   return table;
}
static constexpr auto KNIGHT_MOVEMENT_TABLE
   = generateMovementTable<MovementTableType::knight>();
static constexpr auto KING_MOVEMENT_TABLE
   = generateMovementTable<MovementTableType::king>();
static constexpr auto PAWN_ATTACK_WHITE_MOVEMENT_TABLE
   = generateMovementTable<MovementTableType::pawnAttackWhite>();
static constexpr auto PAWN_ATTACK_BLACK_MOVEMENT_TABLE
   = generateMovementTable<MovementTableType::pawnAttackBlack>();

//sliding pieces
static constexpr Board::Bitboard generateRookBlockerMask(int squareIndex)
{
   Board::Bitboard mask {};
   int rank = squareIndex / 8;
   int file = squareIndex & 7;
   auto testOffset = [&](int offset, bool isFileOffset)
   {
      if(isFileOffset)
      {
         int newFile = file + offset;
         if(newFile < 7 && newFile > 0)
            mask |= 1ULL << (squareIndex + offset);
      }
      else
      {
         int newRank = rank + offset;
         if(newRank < 7 && newRank > 0)
            mask |= 1ULL << (squareIndex + offset * 8);
      }
   };
   for(int i = -6; i <= 6; ++i)
   {
      if(i == 0) continue;
      testOffset(i, true);
      testOffset(i, false);
   }
   return mask;
}
static constexpr Board::Bitboard generateBishopBlockerMask(int squareIndex)
{
   Board::Bitboard mask {};
   int rank = squareIndex / 8;
   int file = squareIndex & 7;
   auto testOffset = [&](int fileOffset, bool reversedRankOffset)
   {
      int newFile = file + fileOffset;
      int newRank = rank + (reversedRankOffset ? -fileOffset : fileOffset);
      if(newFile > 0 && newFile < 7 && newRank > 0 && newRank < 7)
         mask |= 1ULL << (newFile + newRank * 8);
   };
   for(int i = -6; i <= 6; ++i)
   {
      if(i == 0) continue;
      testOffset(i, true);
      testOffset(i, false);
   }
   return mask;
}
static constexpr std::vector<Board::Bitboard> generateBlockerBitboards(
   Board::Bitboard blockerMask)
{
   std::vector<Board::Bitboard> result(1ULL << std::popcount(blockerMask));
   result[0] = 0;
   Board::Bitboard blockerBoard = blockerMask;
   std::size_t blockerBoardIndex = 1;
   while(blockerBoard)
   {
      result[blockerBoardIndex++] = blockerBoard;
      blockerBoard = (blockerBoard - 1) & blockerMask;
   }
   return result;
}
static Board::Bitboard generateSlidingPieceMovementBitboard(
   std::size_t index, Board::Bitboard blockerBitboard,
   const std::array<std::pair<int, int>, 4>& directions)
{
   Board::Bitboard result {};
   int startRank = static_cast<int>(index) / 8;
   int startFile = static_cast<int>(index) & 7;
   for(auto direction : directions)
   {
      int file = startFile + direction.first,
         rank = startRank + direction.second;
      while(rank >= 0 && rank < 8 && file >= 0 && file < 8)
      {
         Board::Bitboard moveBitboard = 1ULL << (file + rank * 8);
         result |= moveBitboard;
         if(blockerBitboard & moveBitboard) break;
         file += direction.first;
         rank += direction.second;
      }
   }
   return result;
}
static Board::Bitboard generateRookMovementBitboard(
   std::size_t index, Board::Bitboard blockerBitboard)
{
   static constexpr std::array<std::pair<int, int>, 4> ROOK_DIRECTIONS
      = {{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};
   return generateSlidingPieceMovementBitboard(index, blockerBitboard,
      ROOK_DIRECTIONS);
}
static Board::Bitboard generateBishopMovementBitboard(
   std::size_t index, Board::Bitboard blockerBitboard)
{
   static constexpr std::array<std::pair<int, int>, 4> BISHOP_DIRECTIONS
      = {{{1, 1}, {1, -1}, {-1, 1}, {-1, -1}}};
   return generateSlidingPieceMovementBitboard(index, blockerBitboard,
      BISHOP_DIRECTIONS);
}
static Board::Bitboard generateMagic(
   std::vector<Board::Bitboard>& magicMoveBitboards,
   const std::vector<Board::Bitboard>& blockerBitboards,
   const std::vector<Board::Bitboard>& moveBitboards,
   Board::Bitboard blockerMask)
{
   static constexpr auto random64 = []() -> std::uint64_t
   {
      static std::uint64_t state = xorshift64star(1);
      state = xorshift64star(state);
      return state;
   };
   std::size_t blockerBitboardsSize = 1ULL << std::popcount(blockerMask);
   constexpr int MAX_ATTEMPTS = 100000000;
   std::uint64_t magic = 1;
   for(int i {}; i < MAX_ATTEMPTS; ++i)
   {
      magic = random64() & random64() & random64();
      if(std::popcount((blockerMask * magic) & 0xFF00000000000000ULL) < 6)
         continue;
      magicMoveBitboards.assign(1ULL << std::popcount(blockerMask), ~0ULL);
      bool valid = true;
      for(std::size_t j {}; j < blockerBitboardsSize; ++j)
      {
         Board::Bitboard blockerBoard = blockerBitboards[j];
         std::size_t index
            = (blockerBoard * magic) >> (64 - std::popcount(blockerMask));
         if(magicMoveBitboards[index] == ~0ULL)
            magicMoveBitboards[index] = moveBitboards[j];
         else if(magicMoveBitboards[index] != moveBitboards[j])
         {
            valid = false;
            break;
         }
      }
      if(valid) return magic;
   }
   std::cerr << "Failed to generate magic bitboards!\n" << std::flush;
   std::quick_exit(1);
}
template<SlidingPieceType T>
static constexpr auto generateBlockerMasks()
{
   using enum SlidingPieceType;
   std::array<Board::Bitboard, 64> masks;
   for(int i {}; i < 64; ++i)
   {
      if constexpr(T == rook) masks[i] = generateRookBlockerMask(i);
      if constexpr(T == bishop) masks[i] = generateBishopBlockerMask(i);
   }
   return masks;
}
static constexpr auto ROOK_BLOCKER_MASKS
   = generateBlockerMasks<SlidingPieceType::rook>();
static constexpr auto BISHOP_BLOCKER_MASKS
   = generateBlockerMasks<SlidingPieceType::bishop>();
template<SlidingPieceType T>
MoveGenerator::SlidingPieceMoveIndexes<T>::SlidingPieceMoveIndexes()
{
   using enum SlidingPieceType;
   if constexpr(T == SlidingPieceType::rook)
      m_blockerMasks = &ROOK_BLOCKER_MASKS;
   if constexpr(T == SlidingPieceType::bishop)
      m_blockerMasks = &BISHOP_BLOCKER_MASKS; 
   for(int i {}; i < 64; ++i)
   {
      Board::Bitboard blockerMask = (*m_blockerMasks)[i];
      
      m_blockerBitboards[i] = generateBlockerBitboards(blockerMask);
      std::size_t blockersCount = m_blockerBitboards[i].size();

      std::vector<Board::Bitboard> moveBitboards(blockersCount);
      for(std::size_t j {}; j < blockersCount; ++j)
      {
         if constexpr(T == rook)
            moveBitboards[j] = generateRookMovementBitboard(i,
               m_blockerBitboards[i][j]);
         if constexpr(T == bishop)
            moveBitboards[j] = generateBishopMovementBitboard(i,
               m_blockerBitboards[i][j]);
      }
      m_magicMovevementTable[i].resize(blockersCount);
      m_magics[i] = generateMagic(m_magicMovevementTable[i],
         m_blockerBitboards[i], moveBitboards, blockerMask);
   }
}
template<SlidingPieceType T>
Board::Bitboard MoveGenerator::SlidingPieceMoveIndexes<T>::at(
   std::size_t index, Board::Bitboard ownOccupation,
   Board::Bitboard opponentOccupation) const
{
   using enum SlidingPieceType;
   Board::Bitboard blockerMask = (*m_blockerMasks)[index];
   Board::Bitboard blockerBoard = (ownOccupation | opponentOccupation)
      & blockerMask;
   return m_magicMovevementTable[index][(blockerBoard * m_magics[index])
      >> (64 - std::popcount(blockerMask))] & ~ownOccupation;
}
const std::array<Board::Bitboard, 64>&
   MoveGenerator::getKnightMovementTable() const
{
   return KNIGHT_MOVEMENT_TABLE;
}
const std::array<Board::Bitboard, 64>&
   MoveGenerator::getKingMovementTable() const
{
   return KING_MOVEMENT_TABLE;
}
const MoveGenerator::SlidingPieceMoveIndexes<SlidingPieceType::rook>&
   MoveGenerator::getRookMoveIndexes() const
{
   return m_rookMoveIndexes;
}
const MoveGenerator::SlidingPieceMoveIndexes<SlidingPieceType::bishop>&
   MoveGenerator::getBishopMoveIndexes() const
{
   return m_bishopMoveIndexes;
}
void MoveGenerator::generate(MoveMakerBase& maker) const
{
   using enum Piece::Color;
   using enum Piece::Type;
   static auto& bitboards = m_board.getBitboards();
   auto state = m_board.getGameState();
   Piece::Color pieceColor = (state.flags & GameState::WHITE_TO_MOVE) 
      ? white : black;
   Board::Bitboard opponentOccupationBitboard = bitboards.getOccupationBoard(
      pieceColor == white ? black : white),
      ownOccupationBitboard = bitboards.getOccupationBoard(pieceColor),
      unOccupiedBitboard = ~(opponentOccupationBitboard
         | ownOccupationBitboard);
   //pawns
   Board::Bitboard pawnBitboard = bitboards.getPieceBoard(Piece(pawn,
      pieceColor));
   while(pawnBitboard)
   {
      std::size_t index = static_cast<std::size_t>(std::countr_zero(
         pawnBitboard));
      std::size_t pushIndex = index + (pieceColor == white ? -8 : 8);
      if(pushIndex < 64)
      {
         std::size_t pushRank = pushIndex / 8;
         bool promote = pushRank == 0 || pushRank == 7;
         if((1ULL << pushIndex) & unOccupiedBitboard)
         {
            maker.addMoveEntry({index, pushIndex}, promote);
            if(!promote)
            {
               if(pieceColor == white)
               {
                  std::size_t doublePushIndex = index - 16;
                  if(pushRank == 5 
                     && (1ULL << doublePushIndex) & unOccupiedBitboard)
                     maker.addMoveEntry({index, doublePushIndex});
               }
               else
               {
                  std::size_t doublePushIndex = index + 16;
                  if(pushRank == 2
                     && (1ULL << doublePushIndex) & unOccupiedBitboard)
                     maker.addMoveEntry({index, doublePushIndex});
               }
            }
         }
         Board::Bitboard attackMovementBitboard = pieceColor == white
            ? PAWN_ATTACK_WHITE_MOVEMENT_TABLE[index]
            : PAWN_ATTACK_BLACK_MOVEMENT_TABLE[index];
         Board::Bitboard attackBitboard = opponentOccupationBitboard
            & attackMovementBitboard;
         while(attackBitboard)
         {
            std::size_t attackIndex = static_cast<std::size_t>(
               std::countr_zero(attackBitboard));
            maker.addMoveEntry({index, attackIndex}, promote);
            attackBitboard &= attackBitboard - 1;
         }
         if(state.enPassantTarget != INVALID_INDEX)
         {
            Board::Bitboard enPassantkBitboard
               = (1ULL << state.enPassantTarget) & attackMovementBitboard;
            if(enPassantkBitboard)
               maker.addMoveEntry({index, state.enPassantTarget},
                  false/*promote*/, true/*en passant*/);
         }
      }
      pawnBitboard &= pawnBitboard - 1;
   }
   //rooks
   Board::Bitboard rookBitboard = bitboards.getPieceBoard(Piece(rook,
      pieceColor));
   while(rookBitboard)
   {
      std::size_t index = static_cast<std::size_t>(std::countr_zero(
         rookBitboard));
      Board::Bitboard moveBitboard = m_rookMoveIndexes.at(index,
         ownOccupationBitboard, opponentOccupationBitboard);
      while(moveBitboard)
      {
         std::size_t moveIndex = static_cast<std::size_t>(std::countr_zero(
            moveBitboard));
         maker.addMoveEntry({index, moveIndex});
         moveBitboard &= moveBitboard - 1;
      }
      rookBitboard &= rookBitboard - 1;
   }
   //knights
   Board::Bitboard knightBitboard = bitboards.getPieceBoard(Piece(knight,
      pieceColor));
   while(knightBitboard)
   {
      std::size_t index = static_cast<std::size_t>(std::countr_zero(
         knightBitboard));
      Board::Bitboard moveBitboard = KNIGHT_MOVEMENT_TABLE[index]
         & ~ownOccupationBitboard;
      while(moveBitboard)
      {
         std::size_t moveIndex = static_cast<std::size_t>(std::countr_zero(
            moveBitboard));
         maker.addMoveEntry({index, moveIndex});
         moveBitboard &= moveBitboard - 1;
      }
      knightBitboard &= knightBitboard - 1;
   }
   //bishops
   Board::Bitboard bishopBitboard = bitboards.getPieceBoard(Piece(bishop,
      pieceColor));
   while(bishopBitboard)
   {
      std::size_t index = static_cast<std::size_t>(std::countr_zero(
         bishopBitboard));
      Board::Bitboard moveBitboard = m_bishopMoveIndexes.at(index,
         ownOccupationBitboard, opponentOccupationBitboard);
      while(moveBitboard)
      {
         std::size_t moveIndex = static_cast<std::size_t>(std::countr_zero(
            moveBitboard));
         maker.addMoveEntry({index, moveIndex});
         moveBitboard &= moveBitboard - 1;
      }
      bishopBitboard &= bishopBitboard - 1;
   }
   //queens
   Board::Bitboard queenBitboard = bitboards.getPieceBoard(Piece(queen,
      pieceColor));
   while(queenBitboard)
   {
      std::size_t index = static_cast<std::size_t>(std::countr_zero(
         queenBitboard));
      Board::Bitboard moveBitboard = m_bishopMoveIndexes.at(index,
         ownOccupationBitboard, opponentOccupationBitboard)
         | m_rookMoveIndexes.at(index, ownOccupationBitboard,
         opponentOccupationBitboard);
      while(moveBitboard)
      {
         std::size_t moveIndex = static_cast<std::size_t>(std::countr_zero(
            moveBitboard));
         maker.addMoveEntry({index, moveIndex});
         moveBitboard &= moveBitboard - 1;
      }
      queenBitboard &= queenBitboard - 1;
   }
   //king
   Board::Bitboard kingBitboard = bitboards.getPieceBoard(Piece(king,
      pieceColor));
   while(kingBitboard)
   {
      std::size_t index = static_cast<std::size_t>(std::countr_zero(
         kingBitboard));
      Board::Bitboard moveBitboard = KING_MOVEMENT_TABLE[index]
         & ~ownOccupationBitboard;
      while(moveBitboard)
      {
         std::size_t moveIndex = static_cast<std::size_t>(std::countr_zero(
            moveBitboard));
         maker.addMoveEntry({index, moveIndex});
         moveBitboard &= moveBitboard - 1;
      }
      //no 960 support for castling
      //king side
      if(state.flags & ((pieceColor == white) ? GameState::WHITE_CASTLE_K 
         : GameState::BLACK_CASTLE_K) 
         && (1ULL << (index + 1)) & unOccupiedBitboard
         && (1ULL << (index + 2)) & unOccupiedBitboard
         && !isThreatened(index, pieceColor)
         && !isThreatened(index + 1, pieceColor)
         && !isThreatened(index + 2, pieceColor))
         maker.addMoveEntry({index, index + 2});
      //queen side
      if(state.flags & ((pieceColor == white) ? GameState::WHITE_CASTLE_Q
         : GameState::BLACK_CASTLE_Q)
         && (1ULL << (index - 1)) & unOccupiedBitboard
         && (1ULL << (index - 2)) & unOccupiedBitboard
         && (1ULL << (index - 3)) & unOccupiedBitboard
         && !isThreatened(index, pieceColor)
         && !isThreatened(index - 1, pieceColor)
         && !isThreatened(index - 2, pieceColor))
         maker.addMoveEntry({index, index - 2});
      kingBitboard &= kingBitboard - 1;
   }
   maker.m_moveEntriesIterator = maker.m_moveEntries.begin();
}
bool MoveGenerator::isThreatened(std::size_t index, Piece::Color color) const
{
   using enum Piece::Color;
   using enum Piece::Type;
   static auto& bitboards = m_board.getBitboards();

   //testing from king's position so pawns' direction is reversed
   Board::Bitboard pawnAttackBitboard = color == white
      ? PAWN_ATTACK_WHITE_MOVEMENT_TABLE[index]
      : PAWN_ATTACK_BLACK_MOVEMENT_TABLE[index];
   Board::Bitboard pawnIndexesBitboard = bitboards.getPieceBoard(Piece(pawn, 
      color == white ? black : white));
   if(pawnAttackBitboard & pawnIndexesBitboard) return true;

   Board::Bitboard knightIndexesBitboard = KNIGHT_MOVEMENT_TABLE[index]
      & bitboards.getPieceBoard(Piece(knight,
      color == white ? black : white));
   if(knightIndexesBitboard) return true;
   Board::Bitboard kingIndexesBitboard = KING_MOVEMENT_TABLE[index]
      & bitboards.getPieceBoard(Piece(king,
      color == white ? black : white));
   if(kingIndexesBitboard) return true;

   Board::Bitboard ocuppiedBitboard
      = bitboards.getOccupationBoard(Piece::white) 
      | bitboards.getOccupationBoard(Piece::black);
   Board::Bitboard queenBitboard = bitboards.getPieceBoard(Piece(queen,
      color == white ? black : white));
   Board::Bitboard rookBitboard = bitboards.getPieceBoard(Piece(rook,
      color == white ? black : white));
   Board::Bitboard rookAttackBitboard = m_rookMoveIndexes.at(index, 0,
      ocuppiedBitboard);
   if(rookBitboard & rookAttackBitboard || queenBitboard & rookAttackBitboard)
      return true;
   
   Board::Bitboard bishopBitboard = bitboards.getPieceBoard(Piece(bishop,
      color == white ? black : white));
   Board::Bitboard bishopAttackBitboard = m_bishopMoveIndexes.at(index, 0,
      ocuppiedBitboard);
   if(bishopBitboard & bishopAttackBitboard || queenBitboard
      & bishopAttackBitboard)
      return true;
   return false;
}
using Directions = std::array<std::pair<int, int>, 4>;
static constexpr Directions ROOK_DIRECTIONS = {{{1, 0}, {-1, 0}, {0, 1},
   {0, -1}}};
static constexpr Directions BISHOP_DIRECTIONS 
= {{{1, 1}, {-1, -1},
   {-1, 1}, {1, -1}}};
template<Piece::Type T>
static Directions getDirections()
{
   using enum Piece::Type;
   if constexpr(T == rook)
      return ROOK_DIRECTIONS;
   else if constexpr(T == bishop)
      return BISHOP_DIRECTIONS;
   else return {};
}
template class MoveGenerator::SlidingPieceMoveIndexes<SlidingPieceType::rook>;
template class
   MoveGenerator::SlidingPieceMoveIndexes<SlidingPieceType::bishop>;