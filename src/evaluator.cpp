#include <bit>
#include <algorithm>

#include <evaluator.hpp>

Evaluator::Evaluator(const Board& board, const MoveGenerator& moveGenerator)
   : m_board(board), m_moveGenerator(moveGenerator) {}
ibv::Score Evaluator::getPieceTypeValue(Piece::Type piece)
{
   switch(piece)
   {
      using enum Piece::Type;
      case pawn:
         return PAWN_VALUE;
      case knight:
         return KNIGHT_VALUE;
      case bishop:
         return BISHOP_VALUE;
      case rook:
         return ROOK_VALUE;
      case queen:
         return QUEEN_VALUE;
      default:
         return 0;
   }
}
//passed pawns are considered elsewhere
static constexpr std::array<ibv::Score, 64> OPENING_PAWN_POSITION_BONUS_TABLE
{
   0_cp,  0_cp,  0_cp,  0_cp,   0_cp,   0_cp,   0_cp,  0_cp,
   0_cp,  0_cp,  0_cp,  0_cp,   0_cp,   0_cp,   0_cp,  0_cp,
   10_cp, 10_cp, 20_cp, 30_cp,  30_cp,  20_cp,  10_cp, 10_cp,
   5_cp,  5_cp,  5_cp,  20_cp,  20_cp,  10_cp,  5_cp,  5_cp,
   0_cp, -5_cp,  5_cp,  20_cp,  20_cp, -10_cp, -5_cp,  0_cp,
   5_cp,  0_cp,  5_cp,  0_cp,   0_cp,  -20_cp,  0_cp,  5_cp,
   0_cp,  5_cp,  5_cp, -25_cp, -25_cp,  15_cp,  5_cp,  0_cp,
   0_cp,  0_cp,  0_cp,  0_cp,   0_cp,   0_cp,   0_cp,  0_cp
};
static constexpr std::array<ibv::Score, 64> ENDGAME_PAWN_POSITION_BONUS_TABLE
{
   //passed pawns are considered elsewhere
    0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,
    0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,
    20_cp, 20_cp, 20_cp, 20_cp, 20_cp, 20_cp, 20_cp, 20_cp,
    10_cp, 10_cp, 10_cp, 10_cp, 10_cp, 10_cp, 10_cp, 10_cp,
    5_cp,  5_cp,  5_cp,  5_cp,  5_cp,  5_cp,  5_cp,  5_cp,
    0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,
    0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,
    0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp
};
static constexpr std::array<ibv::Score, 64> OPENING_ROOK_POSITION_BONUS_TABLE
{
    0_cp,   0_cp,  0_cp,  0_cp,  0_cp,  0_cp,   0_cp,  0_cp,
    15_cp,  25_cp, 25_cp, 25_cp, 25_cp, 25_cp,  25_cp, 15_cp,
   -5_cp,  -5_cp, -5_cp, -5_cp, -5_cp, -5_cp,  -5_cp, -5_cp,
   -5_cp,  -5_cp, -5_cp, -5_cp, -5_cp, -5_cp,  -5_cp, -5_cp,
   -5_cp,  -5_cp, -5_cp, -5_cp, -5_cp, -5_cp,  -5_cp, -5_cp,
   -10_cp, -5_cp, -5_cp,  0_cp,  0_cp, -5_cp,  -5_cp, -10_cp,
   -10_cp, -5_cp,  0_cp,  0_cp,  0_cp,  0_cp,  -5_cp, -10_cp,
    0_cp,  -5_cp,  5_cp,  10_cp, 10_cp, 10_cp, -5_cp,  0_cp
};
static constexpr std::array<ibv::Score, 64> ENDGAME_ROOK_POSITION_BONUS_TABLE
{
   -5_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, -5_cp,
    0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp,  0_cp,
    0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp,  0_cp,
    0_cp, 0_cp, 0_cp, 5_cp, 5_cp, 0_cp, 0_cp,  0_cp,
    0_cp, 0_cp, 0_cp, 5_cp, 5_cp, 0_cp, 0_cp,  0_cp,
    0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp,  0_cp,
    0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp,  0_cp,
   -5_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, -5_cp
};
static constexpr std::array<ibv::Score, 64> OPENING_KNIGHT_POSITION_BONUS_TABLE
{
   -50_cp, -30_cp, -20_cp, -20_cp, -20_cp, -20_cp,  -30_cp, -50_cp, 
   -40_cp, -20_cp,  0_cp,   0_cp,   0_cp,   0_cp,  -20_cp,  -40_cp,
   -30_cp,  0_cp,   10_cp,  20_cp,  20_cp,  10_cp,  0_cp,   -30_cp,
   -30_cp,  5_cp,   15_cp,  25_cp,  25_cp,  15_cp,  5_cp,   -30_cp,
   -30_cp,  0_cp,   15_cp,  25_cp,  25_cp,  15_cp,  0_cp,   -30_cp,
   -20_cp,  5_cp,   15_cp,  20_cp,  20_cp,  20_cp,  5_cp,   -20_cp,
   -40_cp, -20_cp,  0_cp,   10_cp,  10_cp,  0_cp,  -20_cp,  -40_cp,
   -50_cp, -20_cp, -20_cp, -20_cp, -20_cp, -20_cp, -20_cp,  -50_cp
};
static constexpr std::array<ibv::Score, 64> ENDGAME_KNIGHT_POSITION_BONUS_TABLE
{
   -40_cp, -30_cp, -20_cp, -20_cp, -20_cp, -20_cp, -30_cp, -40_cp, 
   -30_cp, -10_cp, -5_cp,  -5_cp,  -5_cp,  -5_cp,  -10_cp, -30_cp,
   -20_cp,  0_cp,   0_cp,   5_cp,   5_cp,   0_cp,   0_cp,  -20_cp,
   -20_cp,  0_cp,   0_cp,   10_cp,  10_cp,  0_cp,   0_cp,  -20_cp,
   -20_cp,  0_cp,   0_cp,   10_cp,  10_cp,  0_cp,   0_cp,  -20_cp,
   -20_cp,  0_cp,   0_cp,   5_cp,   5_cp,   0_cp,   0_cp,  -20_cp,
   -30_cp, -10_cp, -5_cp,  -5_cp,  -5_cp,  -5_cp,  -10_cp, -30_cp,
   -40_cp, -30_cp, -20_cp, -20_cp, -20_cp, -20_cp, -30_cp, -40_cp
};
static constexpr std::array<ibv::Score, 64> OPENING_BISHOP_POSITION_BONUS_TABLE
{
   -20_cp, -10_cp, -10_cp, -10_cp, -10_cp, -10_cp, -10_cp, -20_cp,
   -10_cp,  0_cp,   0_cp,   0_cp,   0_cp,   0_cp,   0_cp,  -10_cp,
    0_cp,   0_cp,   5_cp,   20_cp,  20_cp,  5_cp,   0_cp,   10_cp,
    0_cp,   5_cp,   15_cp,  5_cp,   5_cp,   5_cp,   15_cp,  0_cp,
    0_cp,   5_cp,   20_cp,  5_cp,   5_cp,   20_cp,  0_cp,   5_cp,
   -5_cp,   15_cp,  0_cp,   15_cp,  15_cp,  0_cp,   15_cp, -5_cp,
   -10_cp,  20_cp,  5_cp,   0_cp,   0_cp,   0_cp,   20_cp, -10_cp,
   -20_cp, -10_cp, -15_cp, -15_cp, -15_cp, -15_cp, -10_cp, -20_cp
};
static constexpr std::array<ibv::Score, 64> ENDGAME_BISHOP_POSITION_BONUS_TABLE
{
   -20_cp, -10_cp, -10_cp, -10_cp, -10_cp, -10_cp, -10_cp, -20_cp,
   -10_cp,  5_cp,   0_cp,   0_cp,   0_cp,   0_cp,   5_cp,  -10_cp,
   -10_cp,  0_cp,   5_cp,   10_cp,  10_cp,  5_cp,   0_cp,  -10_cp,
   -10_cp,  0_cp,   10_cp,  10_cp,  10_cp,  10_cp,  0_cp,  -10_cp,
   -10_cp,  0_cp,   10_cp,  10_cp,  10_cp,  10_cp,  0_cp,  -10_cp,
   -10_cp,  0_cp,   5_cp,   10_cp,  10_cp,  5_cp,   0_cp,  -10_cp,
   -10_cp,  5_cp,   0_cp,   0_cp,   0_cp,   0_cp,   5_cp,  -10_cp,
   -20_cp, -10_cp, -10_cp, -10_cp, -10_cp, -10_cp, -10_cp, -20_cp
};
static constexpr std::array<ibv::Score, 64> OPENING_QUEEN_POSITION_BONUS_TABLE
{
    0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,
    5_cp,  10_cp, 10_cp, 10_cp, 10_cp, 10_cp, 10_cp, 5_cp,
   -5_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp, -5_cp,
   -5_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp, -5_cp,
   -5_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp, -5_cp,
   -5_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp,  0_cp, -5_cp,
   -5_cp,  0_cp,  5_cp,  5_cp,  5_cp,  0_cp,  0_cp, -5_cp,
   -5_cp, -5_cp, -5_cp,  5_cp,  0_cp,  0_cp, -5_cp, -5_cp
};
static constexpr std::array<ibv::Score, 64> ENDGAME_QUEEN_POSITION_BONUS_TABLE
{
    0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp,  0_cp,
    0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp,  0_cp,
   -5_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, -5_cp,
   -5_cp, 0_cp, 0_cp, 5_cp, 5_cp, 0_cp, 0_cp, -5_cp,
   -5_cp, 0_cp, 0_cp, 5_cp, 5_cp, 0_cp, 0_cp, -5_cp,
   -5_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, -5_cp,
   -5_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, -5_cp,
    0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp, 0_cp,  0_cp
};
static constexpr std::array<ibv::Score, 64> OPENING_KING_POSITION_BONUS_TABLE
{
   -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp,
   -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp,
   -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp,
   -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp,
   -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp, -75_cp,
   -40_cp, -55_cp, -55_cp, -55_cp, -55_cp, -55_cp, -55_cp, -40_cp,
    0_cp,   0_cp,  -30_cp, -50_cp, -50_cp, -30_cp,  0_cp,   0_cp,
    15_cp,  35_cp,  30_cp, -35_cp, -35_cp, -30_cp,  40_cp,  20_cp
};
static constexpr std::array<ibv::Score, 64> ENDGAME_KING_POSITION_BONUS_TABLE
{
   -50_cp, -30_cp, -20_cp, -15_cp, -15_cp, -20_cp, -30_cp, -50_cp,
   -30_cp, -20_cp,  10_cp,  20_cp,  20_cp,  10_cp, -20_cp, -30_cp,
   -30_cp, -5_cp,   30_cp,  40_cp,  40_cp,  30_cp, -5_cp,  -30_cp,
   -30_cp, -5_cp,   45_cp,  55_cp,  55_cp,  45_cp, -5_cp,  -30_cp,
   -30_cp, -5_cp,   45_cp,  55_cp,  55_cp,  45_cp, -5_cp,  -30_cp,
   -30_cp, -5_cp,   30_cp,  40_cp,  40_cp,  30_cp, -5_cp,  -30_cp,
   -30_cp, -20_cp,  10_cp,  20_cp,  20_cp,  10_cp, -20_cp, -30_cp,
   -50_cp, -30_cp, -20_cp, -15_cp, -15_cp, -20_cp, -30_cp, -50_cp
};
template<Piece::Type T, bool Opening>
ibv::Score piecePositionBonus(std::size_t index, Piece::Color color)
{
   if(color == Piece::black)
   {
      std::size_t flippedRank = 7 - index / 8;
      index = flippedRank * 8 + index % 8;
   }
   using enum Piece::Type;
   if constexpr(Opening)
   {
      if constexpr(T == pawn) return OPENING_PAWN_POSITION_BONUS_TABLE[index];
      if constexpr(T == rook) return OPENING_ROOK_POSITION_BONUS_TABLE[index];
      if constexpr(T == knight)
         return OPENING_KNIGHT_POSITION_BONUS_TABLE[index];
      if constexpr(T == bishop)
         return OPENING_BISHOP_POSITION_BONUS_TABLE[index];
      if constexpr(T == queen)
         return OPENING_QUEEN_POSITION_BONUS_TABLE[index];
      if constexpr(T == king) return 0;
   }
   else
   {
      if constexpr(T == pawn) return ENDGAME_PAWN_POSITION_BONUS_TABLE[index];
      if constexpr(T == rook) return ENDGAME_ROOK_POSITION_BONUS_TABLE[index];
      if constexpr(T == knight)
         return ENDGAME_KNIGHT_POSITION_BONUS_TABLE[index];
      if constexpr(T == bishop)
         return ENDGAME_BISHOP_POSITION_BONUS_TABLE[index];
      if constexpr(T == queen)
         return ENDGAME_QUEEN_POSITION_BONUS_TABLE[index];
      if constexpr(T == king) return 0;
   }
}
ibv::Score Evaluator::evaluate() const
{
   using enum Piece::Color;
   using enum Piece::Type;
   static auto& bitboards = m_board.getBitboards();

   Board::Bitboard whiteOccupationBitboard
      = bitboards.getOccupationBoard(white),
      blackOccupationBitboard = bitboards.getOccupationBoard(black),
      occupationBitboard = whiteOccupationBitboard | blackOccupationBitboard;
   static auto& bisopMoveIndexes = m_moveGenerator.getBishopMoveIndexes();
   static auto& rookMoveIndexes = m_moveGenerator.getRookMoveIndexes();
   auto state = m_board.getGameState();
   ibv::Score evaluation {}, openingEvaluation {}, endgameEvaluation {};
   std::array<Board::Bitboard, 2> kingZone {};
   for(Piece::Color color : {black, white})
   {
      auto openingValue = 0_p, endgameValue = 0_p;

      Board::Bitboard kingBitboard = bitboards.getPieceBoard(Piece(king,
         color));
      std::size_t index = static_cast<std::size_t>(std::countr_zero(
         kingBitboard));
      openingValue += piecePositionBonus<king, true>(index, color);
      endgameValue += piecePositionBonus<king, false>(index, color);
      kingZone[color] = getKingZone(index, color);

      if(color == black)
      {
         openingValue = -openingValue;
         endgameValue = -endgameValue;
      }
      openingEvaluation += openingValue;
      endgameEvaluation += endgameValue;
   }
   PieceFrequency pieceFrequency {};
   std::array<AttackScore, 2> attackScore {};
   std::array<int, 2> attackerCount {};
   std::array<bool, 2> differentColoredBishops {};
   std::array<FileData, 8> files {};
   for(Piece::Color color : {black, white})
   {
      auto value = 0_p, openingValue = 0_p, endgameValue = 0_p;

      Board::Bitboard pawnBitboard = bitboards.getPieceBoard(Piece(pawn,
         color));
      while(pawnBitboard)
      {
         ++pieceFrequency[Piece(pawn, color)];
         std::size_t index = static_cast<std::size_t>(std::countr_zero(
            pawnBitboard));
         FileData::PawnData& pawnData = files[index % 8].pawnData[color];
         std::size_t advancement = index / 8;
         if(!pawnData.count) pawnData.firstRank = advancement;
         pawnData.lastRank = advancement;
         ++pawnData.count;

         value += PAWN_VALUE;
         openingValue += piecePositionBonus<pawn, true>(index, color);
         endgameValue += piecePositionBonus<pawn, false>(index, color);
   
         pawnBitboard &= pawnBitboard - 1;
      }
      Board::Bitboard rookBitboard = bitboards.getPieceBoard(Piece(rook,
         color));
      while(rookBitboard)
      {
         ++pieceFrequency[Piece(rook, color)];
         std::size_t index = static_cast<std::size_t>(std::countr_zero(
            rookBitboard));
         ++files[index & 7].rookCount[color];
         value += ROOK_VALUE;
         openingValue += piecePositionBonus<rook, true>(index, color);
         endgameValue += piecePositionBonus<rook, false>(index, color);

         Board::Bitboard rookMoveBitboard
            = rookMoveIndexes.at(index, 0, occupationBitboard);
         addKingZoneAttacker<rook>(attackerCount[color], attackScore[color],
            rookMoveBitboard, kingZone[color == white ? black : white]);
   
         static constexpr std::array<ibv::Score, 15>
            ENDGAME_ROOK_MOBILITY_ADJUSTMENT
            {-20_cp, -20_cp, -20_cp, -13_cp, -8_cp, -4_cp, -2_cp, 0_cp, 2_cp,
            4_cp, 5_cp, 7_cp, 8_cp, 10_cp, 10_cp};
         endgameValue += ENDGAME_ROOK_MOBILITY_ADJUSTMENT[
            std::popcount(rookMoveBitboard)];

         rookBitboard &= rookBitboard - 1;
      }
      Board::Bitboard knightBitboard = bitboards.getPieceBoard(Piece(knight,
         color));
      while(knightBitboard)
      {
         ++pieceFrequency[Piece(knight, color)];
         std::size_t index = static_cast<std::size_t>(std::countr_zero(
            knightBitboard));
         value += KNIGHT_VALUE;
         openingValue += piecePositionBonus<knight, true>(index, color);
         endgameValue += piecePositionBonus<knight, false>(index, color);

         static const auto& knightMovementTable
            = m_moveGenerator.getKnightMovementTable();
         addKingZoneAttacker<knight>(attackerCount[color], attackScore[color],
            knightMovementTable[index],
            kingZone[color == white ? black : white]);

         knightBitboard &= knightBitboard - 1;
      }
      Board::Bitboard bishopBitboard = bitboards.getPieceBoard(Piece(bishop,
         color));
      bool lightSquaredBishop {}, darkSquaredBishop {};
      while(bishopBitboard)
      {
         ++pieceFrequency[Piece(bishop, color)];
         std::size_t index = static_cast<std::size_t>(std::countr_zero(
            bishopBitboard));
         value += BISHOP_VALUE;
         openingValue += piecePositionBonus<bishop, true>(index, color);
         endgameValue += piecePositionBonus<bishop, false>(index, color);

         Board::Bitboard bishopMoveBitboard
            = bisopMoveIndexes.at(index, 0, occupationBitboard);
         addKingZoneAttacker<bishop>(attackerCount[color], attackScore[color],
            bishopMoveBitboard, kingZone[color == white ? black : white]);

         static constexpr std::array<ibv::Score, 14> BISHOP_MOBILITY_ADJUSTMENT
            {-20_cp, -20_cp, -8_cp, -3_cp, 0_cp, 2_cp, 4_cp, 5_cp, 5_cp,
            6_cp, 7_cp, 8_cp, 10_cp, 10_cp};
         value += BISHOP_MOBILITY_ADJUSTMENT[std::popcount(
            bishopBitboard)];

         if(!lightSquaredBishop && (index & 1) == 0) lightSquaredBishop = true;
         else if(!darkSquaredBishop && index & 1) darkSquaredBishop = true;

         bishopBitboard &= bishopBitboard - 1;
      }
      if(darkSquaredBishop && lightSquaredBishop)
         differentColoredBishops[color] = true;
      Board::Bitboard queenBitboard = bitboards.getPieceBoard(Piece(queen,
         color));
      while(queenBitboard)
      {
         ++pieceFrequency[Piece(queen, color)];
         std::size_t index = static_cast<std::size_t>(std::countr_zero(
            queenBitboard));
         ++files[index & 7].queenCount[color];
         value += QUEEN_VALUE;
         openingValue += piecePositionBonus<queen, true>(index, color);
         endgameValue += piecePositionBonus<queen, false>(index, color);

         Board::Bitboard queenMoveBitboard
            = bisopMoveIndexes.at(index, 0, occupationBitboard)
            | rookMoveIndexes.at(index, 0, occupationBitboard);
         addKingZoneAttacker<queen>(attackerCount[color], attackScore[color],
            queenMoveBitboard, kingZone[color == white ? black : white]);
   
         static constexpr std::array<ibv::Score, 28>
            ENDGAME_QUEEN_MOBILITY_ADJUSTMENT
            {-20_cp, -20_cp, -20_cp, -20_cp, -14_cp, -10_cp, -8_cp, -5_cp,
            -3_cp, -2_cp, 0_cp, 2_cp, 3_cp, 3_cp, 4_cp, 4_cp, 5_cp, 5_cp,
            5_cp, 6_cp, 6_cp, 6_cp, 7_cp, 7_cp, 8_cp, 9_cp, 10_cp, 10_cp};
         endgameValue += ENDGAME_QUEEN_MOBILITY_ADJUSTMENT[
            std::popcount(queenMoveBitboard)];

         queenBitboard &= queenBitboard - 1;
      }
      if(color == black)
      {
         value = -value;
         openingValue = -openingValue;
         endgameValue = -endgameValue;
      }
      evaluation += value;
      openingEvaluation += openingValue;
      endgameEvaluation += endgameValue;
   }
   //low material correction
   if(pieceFrequency[Piece(pawn, white)] == 0
      && pieceFrequency[Piece(pawn, black)] == 0
      && pieceFrequency[Piece(queen, white)] == 0
      && pieceFrequency[Piece(queen, black)] == 0
      && pieceFrequency[Piece(rook, white)] == 0
      && pieceFrequency[Piece(rook, black)] == 0)
   {
      for(auto [color, opponentColor] :
         {std::make_pair(Piece::white, Piece::black),
         std::make_pair(Piece::black, Piece::white)})
      {
         auto bishopFrequency = pieceFrequency[Piece(bishop, color)];
         auto knightFrequency = pieceFrequency[Piece(knight, color)];
         auto opponentBishopFrequency = pieceFrequency[Piece(bishop,
            opponentColor)];
         auto opponentKnightFrequency = pieceFrequency[Piece(knight,
            opponentColor)];

         //no pieces
         if(bishopFrequency == 0 && knightFrequency == 0
            && opponentBishopFrequency == 0 && opponentKnightFrequency == 0)
            return 0;

         //knights only
         if(bishopFrequency == 0 && opponentBishopFrequency == 0)
         {
            //two or less knights vs king
            if(knightFrequency <= 2 && opponentKnightFrequency == 0) return 0;
            //knight vs knight
            if(knightFrequency == 1 && opponentKnightFrequency == 1) return 0;
         }
         //only bishops
         if(knightFrequency == 0 && opponentKnightFrequency == 0)
         {
            if(bishopFrequency == 2 && opponentBishopFrequency == 0
               && !differentColoredBishops[color])
               return 0;
            if(bishopFrequency <= 2 && opponentBishopFrequency <= 1) return 0;
         }
         //2 or 1 knights vs bishop
         if(bishopFrequency == 1 && knightFrequency == 0
            && opponentBishopFrequency == 0 && opponentKnightFrequency <= 2)
            return 0;
      }
   }
   bool whiteToMove = state.flags & GameState::WHITE_TO_MOVE;
   static constexpr ibv::Score OPENING_TEMPO_BONUS = 5_cp; 
   openingEvaluation += whiteToMove ? OPENING_TEMPO_BONUS
      : -OPENING_TEMPO_BONUS;

   evaluateFileData(files, openingEvaluation, endgameEvaluation);
   evaluateKingZoneAttack(attackerCount, attackScore, evaluation);

   Phase phase = getPhase(pieceFrequency);
   evaluation = evaluation + ((openingEvaluation * (PHASE_SCALE - phase))
      + (endgameEvaluation * phase)) / PHASE_SCALE;
   for(Piece::Color color : {black, white})
   {
      //extra material considerations
      auto value = 0_p;
      auto pawnFrequency = pieceFrequency[Piece(pawn, color)];
      //adjust some pieces values based on the number of own pawns
      static constexpr std::array<int, 9> KNIGHT_VALUE_PAWN_COUNT_ADJUSTMENT
         = {-20_cp, -16_cp, -12_cp, -8_cp, -4_cp,  0_cp,  4_cp,  8_cp, 12_cp};
      static constexpr std::array<int, 9> ROOK_VALUE_PAWN_COUNT_ADJUSTMENT
         = {14_cp,  12_cp,   9_cp,  6_cp,  3_cp,  0_cp, -3_cp, -6_cp, -9_cp};
      value += pieceFrequency[Piece(knight, color)]
         * KNIGHT_VALUE_PAWN_COUNT_ADJUSTMENT[pawnFrequency];
      value += pieceFrequency[Piece(rook, color)]
         * ROOK_VALUE_PAWN_COUNT_ADJUSTMENT[pawnFrequency];

      if(pieceFrequency[Piece(bishop, color)] >= 2)
      {
         static constexpr std::array<int, 9> BISHOP_PAIR_VALUE_PAWN_COUNT
            = {35_cp, 35_cp, 34_cp, 31_cp, 29_cp, 27_cp, 24_cp, 22_cp, 20_cp};
         value += BISHOP_PAIR_VALUE_PAWN_COUNT[pawnFrequency];
      }
      if(color == black) value = -value;
      evaluation += value;
   }
   if(!whiteToMove) evaluation = -evaluation;;
   return evaluation * 4;
}
bool Evaluator::possibleZugzwang() const
{
   static auto& bitboards = m_board.getBitboards();
   PieceFrequency pieceFrequency {};
   for(Piece::Color color : {Piece::white, Piece::black})
      for(Piece::Type phasePieceType : {Piece::rook, Piece::knight,
         Piece::bishop, Piece::queen})
      {
         Piece piece = Piece(phasePieceType, color);
         pieceFrequency[piece] = std::popcount(bitboards.getPieceBoard(piece));
      }
   return getPhase(pieceFrequency) >= PHASE_SCALE / 3;
}
Evaluator::Phase Evaluator::getPhase(PieceFrequency& pieceFrequency) const
{
   using enum Piece::Color;
   using enum Piece::Type;
   static constexpr Evaluator::Phase ROOK_PHASE_VALUE = 2, 
      KNIGHT_PHASE_VALUE = 1, BISHOP_PHASE_VALUE = 1, QUEEN_PHASE_VALUE = 4;
   static constexpr Evaluator::Phase TOTAL_PHASE
      = KNIGHT_PHASE_VALUE * 4 + BISHOP_PHASE_VALUE * 4 + ROOK_PHASE_VALUE * 4
      + QUEEN_PHASE_VALUE * 2;

   Evaluator::Phase phase = TOTAL_PHASE;
   phase -= (pieceFrequency[Piece(rook, white)]
      + pieceFrequency[Piece(rook, black)]) * ROOK_PHASE_VALUE;
   phase -= (pieceFrequency[Piece(knight, white)]
      + pieceFrequency[Piece(knight, black)]) * KNIGHT_PHASE_VALUE;
   phase -= (pieceFrequency[Piece(bishop, white)]
      + pieceFrequency[Piece(bishop, black)]) * BISHOP_PHASE_VALUE;
   phase -= (pieceFrequency[Piece(queen, white)]
      + pieceFrequency[Piece(queen, black)]) * QUEEN_PHASE_VALUE;
   if(phase < 0) phase = 0;
   phase = (phase * PHASE_SCALE + (TOTAL_PHASE / 2)) / TOTAL_PHASE;
   return phase;
}
Board::Bitboard Evaluator::getKingZone(std::size_t index, Piece::Color color)
   const
{
   //king zone consists of the kings movement squares + three squares above
   static const auto& kingMovementTable
      = m_moveGenerator.getKingMovementTable();
   Board::Bitboard kingZone = kingMovementTable[index];
   if(color == Piece::white && index / 8 != 0)
      kingZone |= kingMovementTable[index - 8];
   else if(color == Piece::black && index / 8 != 7)
      kingZone |= kingMovementTable[index + 8];
   return kingZone;
}
template<Piece::Type T>
void Evaluator::addKingZoneAttacker(int& attackerCount,
      AttackScore& attackScore, Board::Bitboard attackBitboard,
      Board::Bitboard kingZone) const
{
   using enum Piece::Type;
   AttackScore attackValue;
   if constexpr(T == rook)
   {
      static constexpr AttackScore ROOK_ATTACK_VALUE = 3;
      attackValue = ROOK_ATTACK_VALUE;
   }
   if constexpr(T == knight)
   {
      static constexpr AttackScore KNIGHT_ATTACK_VALUE = 2;
      attackValue = KNIGHT_ATTACK_VALUE;
   }
   if constexpr(T == bishop)
   {
      static constexpr AttackScore BISHOP_ATTACK_VALUE = 2;
      attackValue = BISHOP_ATTACK_VALUE;
   }
   if constexpr(T == queen)
   {
      static constexpr AttackScore QUEEN_ATTACK_VALUE = 5;
      attackValue = QUEEN_ATTACK_VALUE;
   }
   int attackSquareCount = std::popcount(attackBitboard & kingZone);
   if(!attackSquareCount) return;
   ++attackerCount;
   attackScore += attackValue * attackSquareCount;
}
void Evaluator::evaluateKingZoneAttack(
   const std::array<int, 2>& attackerCount,
   const std::array<AttackScore, 2>& attackScore, ibv::Score& evaluation) const
{
   static constexpr std::array<ibv::Score, 100> SAFETY_TABLE = 
   {
      0_cp, 0_cp, 1_cp, 2_cp, 3_cp, 5_cp, 7_cp, 9_cp, 12_cp, 15_cp, 18_cp,
      22_cp, 26_cp, 30_cp, 35_cp, 39_cp, 44_cp, 50_cp, 56_cp, 62_cp, 68_cp,
      75_cp, 82_cp, 85_cp, 89_cp, 97_cp, 105_cp, 113_cp, 122_cp, 131_cp,
      140_cp, 150_cp, 169_cp, 180_cp, 191_cp, 202_cp, 213_cp, 225_cp, 237_cp,
      248_cp, 260_cp, 272_cp, 283_cp, 295_cp, 307_cp, 319_cp, 330_cp, 342_cp,
      354_cp, 366_cp, 377_cp, 389_cp, 401_cp, 412_cp, 424_cp, 436_cp, 448_cp,
      459_cp, 471_cp, 483_cp, 494_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp,
      500_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp,
      500_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp,
      500_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp,
      500_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp, 500_cp
   };

   for(Piece::Color color : {Piece::black, Piece::white})
   {
      static constexpr int MIN_ATTACKER_COUNT = 3;
      if(attackerCount[color] < MIN_ATTACKER_COUNT) continue;
      auto score = SAFETY_TABLE[std::min(attackScore[color], (AttackScore)99)];
      if(color == Piece::white) evaluation += score;
      else evaluation -= score;
   }
}
void Evaluator::evaluateFileData(const std::array<FileData, 8>& files,
   ibv::Score& openingEvaluation, ibv::Score& endgameEvaluation) const
{
   static auto& bitboards = m_board.getBitboards();
   FileData::PawnData previousWhitePawnData {}, previousBlackPawnData {};
   std::size_t whiteKingIndex = std::countr_zero(bitboards.getPieceBoard(
      Piece(Piece::king, Piece::white))),
      blackKingIndex = std::countr_zero(bitboards.getPieceBoard(
      Piece(Piece::king, Piece::black)));
   std::size_t whiteKingRank = whiteKingIndex / 8,
      blackKingRank = blackKingIndex / 8,
      whiteKingFile = whiteKingIndex & 7,
      blackKingFile = blackKingIndex & 7;
   for(std::size_t i {}; i < 8; ++i)
   {
      auto& fileData = files[i];
      auto& pawnData = fileData.pawnData;
      auto whitePawnData = pawnData[Piece::white],
         blackPawnData = pawnData[Piece::black];
      int whiteRookCount = fileData.rookCount[Piece::white], 
         blackRookCount = fileData.rookCount[Piece::black],
         whiteQueenCount = fileData.queenCount[Piece::white],
         blackQueenCount = fileData.queenCount[Piece::black];

      auto nextData = i == 7 ? FileData {} : files[i + 1];
      auto nextWhitePawnData = nextData.pawnData[Piece::white],
         nextBlackPawnData = nextData.pawnData[Piece::black];
      //open files
      static constexpr ibv::Score OPENING_ROOK_OPEN_FILE_BONUS = 25_cp,
         OPENING_QUEEN_OPEN_FILE_BONUS = 5_cp;
      static constexpr ibv::Score OPENING_KING_OPEN_FILE_PENALTY = -40_cp,
         OPENING_NO_PAWN_PROTECTION_PENALTY = -30_cp;
      static constexpr ibv::Score OPENING_ROOK_HALF_OPEN_FILE_BONUS = 10_cp,
         OPENING_QUEEN_HALF_OPEN_FILE_BONUS = 5_cp;
      if(whitePawnData.count == 0 && blackPawnData.count == 0)
      {
         openingEvaluation += whiteRookCount
            * OPENING_ROOK_OPEN_FILE_BONUS;
         openingEvaluation += whiteQueenCount
            * OPENING_QUEEN_OPEN_FILE_BONUS;
         openingEvaluation -= blackRookCount
            * OPENING_ROOK_OPEN_FILE_BONUS;
         openingEvaluation -= blackQueenCount
            * OPENING_QUEEN_OPEN_FILE_BONUS;
         //don't apply to e and d files
         if(i != 3 && i != 4 && (whiteKingFile == i - 1 || whiteKingFile != i
            || whiteKingFile != i + 1))
            openingEvaluation += OPENING_KING_OPEN_FILE_PENALTY;
         if(i != 3 && i != 4 && (blackKingFile == i - 1 || blackKingFile != i
            || blackKingFile != i + 1))
            openingEvaluation -= OPENING_KING_OPEN_FILE_PENALTY;
      }
      else
      {
         if(i != 3 && i != 4)
         {
            //pawn protection
            if(whiteKingFile == i
               && (whitePawnData.count == 0
               || ((whiteKingRank == 7 || whiteKingRank == 6)
               && whiteKingRank - whitePawnData.lastRank > 2)))
               openingEvaluation += OPENING_NO_PAWN_PROTECTION_PENALTY;
            if(blackKingFile == i
               && (blackPawnData.count == 0
               || ((blackKingRank == 0 || blackKingRank == 1)
               && blackPawnData.firstRank - blackKingRank > 2)))
               openingEvaluation -= OPENING_NO_PAWN_PROTECTION_PENALTY;
         }
         if(whitePawnData.count == 0)
         {
            openingEvaluation += whiteRookCount
               * OPENING_ROOK_HALF_OPEN_FILE_BONUS;
            openingEvaluation += whiteQueenCount
               * OPENING_QUEEN_HALF_OPEN_FILE_BONUS;
         }
         else if(blackPawnData.count == 0)
         {
            openingEvaluation -= blackRookCount
               * OPENING_ROOK_HALF_OPEN_FILE_BONUS;
            openingEvaluation -= blackQueenCount
               * OPENING_QUEEN_HALF_OPEN_FILE_BONUS;
         }
      }
      //pawns
      ///pawns also have an advancement bonus on the position tables
      std::array<ibv::Score, 6> OPENING_PASSED_PAWN_ADVANCEMENT_BONUS
         = {10_cp, 10_cp, 15_cp, 30_cp, 70_cp, 120_cp};
      std::array<ibv::Score, 6> ENDGAME_PASSED_PAWN_ADVANCEMENT_BONUS
         = {40_cp, 40_cp, 50_cp, 75_cp,  100_cp, 160_cp};
      static constexpr ibv::Score OPENING_STACKED_PAWN_PENALTY = -15_cp,
         ENDGAME_STACKED_PAWN_PENALTY = -30_cp;
      if(whitePawnData.count)
      {
         if((previousBlackPawnData.count == 0
            || whitePawnData.firstRank <= previousBlackPawnData.firstRank)
            && (blackPawnData.count == 0
            || whitePawnData.firstRank < blackPawnData.firstRank)
            && (nextBlackPawnData.count == 0
            || whitePawnData.firstRank <= nextBlackPawnData.firstRank))
            {
               std::size_t advancementBonusIndex = 6
                  - whitePawnData.firstRank;
               openingEvaluation += OPENING_PASSED_PAWN_ADVANCEMENT_BONUS[
                  advancementBonusIndex];
               endgameEvaluation += ENDGAME_PASSED_PAWN_ADVANCEMENT_BONUS[
                  advancementBonusIndex];
            }
         if(whitePawnData.count > 1)
         {
            openingEvaluation += OPENING_STACKED_PAWN_PENALTY
               * (whitePawnData.count - 1);
            endgameEvaluation += ENDGAME_STACKED_PAWN_PENALTY
               * (whitePawnData.count - 1);
         }
      }
      if(blackPawnData.count)
      {
         if(blackPawnData.lastRank >= previousWhitePawnData.lastRank
            && blackPawnData.lastRank > whitePawnData.lastRank
            && blackPawnData.lastRank >= nextWhitePawnData.lastRank)
         {
            std::size_t advancementBonusIndex = blackPawnData.lastRank - 1;
            openingEvaluation -= OPENING_PASSED_PAWN_ADVANCEMENT_BONUS[
               advancementBonusIndex];
            endgameEvaluation -= ENDGAME_PASSED_PAWN_ADVANCEMENT_BONUS[
               advancementBonusIndex];
         }
         if(blackPawnData.count > 1)
         {
            openingEvaluation -= OPENING_STACKED_PAWN_PENALTY
               * (blackPawnData.count - 1);
            endgameEvaluation -= ENDGAME_STACKED_PAWN_PENALTY
               * (blackPawnData.count - 1);
         }
      }
      previousWhitePawnData = whitePawnData;
      previousBlackPawnData = blackPawnData;
   }
}