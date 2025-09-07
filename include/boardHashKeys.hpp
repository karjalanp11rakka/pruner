#pragma once

#include <utility>
#include <array>

#include <common.hpp>

inline constexpr std::uint64_t xorshift64star(std::uint64_t state)
{
   state ^= state >> 12;
   state ^= state << 25;
   state ^= state >> 27;
   return state * 0x2545F4914F6CDD1DULL;
}
//constexpr generative pseudorandom numbers for Zobrist hashing
struct BoardHashKeys
{
public:
   using Key = std::uint64_t;
   //one number for each piece (except none) at each square with both colors
   using SquareTable = std::array<std::array<Key,
      (Piece::TYPE_MASK | Piece::COLOR_MASK) + 1>, 64>;
   //one number for every possible GameState::flags value
   using StateFlagsTable = std::array<Key, GameState::MAX_FLAGS_VALUE + 1>;
   //one number for every possible en passant file
   using EnPassantTargetTable = std::array<Key, 8>;
   constexpr BoardHashKeys()
   {
      Key state = 1;
      auto squareTableResult = generateSquareTable(state);
      m_squareTable = squareTableResult.first;
      state = squareTableResult.second;
      auto stateFlagsTableResult = generateStateFlagsTable(state);
      m_stateFlagsTable = stateFlagsTableResult.first;
      state = stateFlagsTableResult.second;
      auto enPassantTargetTableResult = generateEnPassantTargetTable(state);
      m_enPassantTargetTable = enPassantTargetTableResult.first;
      state = enPassantTargetTableResult.second;
   }
   const SquareTable& getSquareTable() const
   {
      return m_squareTable;
   }
   const StateFlagsTable& getStateFlagsTable() const
   {
      return m_stateFlagsTable;
   }
   const EnPassantTargetTable& getEnPassantTargetTable() const
   {
      return m_enPassantTargetTable;
   }
private:
   SquareTable m_squareTable;
   StateFlagsTable m_stateFlagsTable;
   EnPassantTargetTable m_enPassantTargetTable;
   static constexpr std::pair<SquareTable, Key>
      generateSquareTable(Key state)
   {
      SquareTable table {};
      for(std::size_t squareIndex {}; squareIndex < 64; ++squareIndex)
         for(std::uint8_t type = Piece::pawn; type != Piece::none;
            ++type)
            {
               for(auto color : {Piece::white, Piece::black})
               {
                  Piece piece(static_cast<Piece::Type>(type), color);
                  state = xorshift64star(state); 
                  table[squareIndex][piece] = state;
               }
            }
      return {table, state};
   }
   static constexpr std::pair<StateFlagsTable, Key>
      generateStateFlagsTable(Key state)
   {
      StateFlagsTable table {};
      for(GameState::Flags stateFlags {};
         stateFlags <= GameState::MAX_FLAGS_VALUE; ++stateFlags)
         {
            state = xorshift64star(state);
            table[stateFlags] = state;
         }
      return {table, state};
   }
   static constexpr std::pair<EnPassantTargetTable, Key>
      generateEnPassantTargetTable(Key state)
   {
      EnPassantTargetTable table {};
      for(std::size_t file {}; file < 8; ++file)
      {
         state = xorshift64star(state);
         table[file] = state;
      }
      return {table, state};
   }
};