#pragma once

#include <cstddef>
#include <cstdint>
#include <bit>

#include <ibv.hpp>
#include <board.hpp>

inline constexpr std::size_t operator""_MB(unsigned long long value)
{
   return value * 1024 * 1024;
}
inline constexpr std::size_t operator""_GB(unsigned long long value)
{
   return value * 1024 * 1024 * 1024;
}
enum TranspositionTableSize : std::size_t
{
   size16MB = 16_MB,
   size32MB = 32_MB,
   size64MB = 64_MB,
   size128MB = 128_MB,
   size256MB = 256_MB,
   size512MB = 512_MB,
   size1GB = 1_GB,
   size2GB = 2_GB
};
template<TranspositionTableSize Size>
class TranspositionTable
{
public:
   struct Entry
   {
      BoardHash::Hash hash {};
      std::uint8_t depth {};
      ibv::Score score {};
      Board::Move move {};
      bool hasValue() const
      {
         return hash;
      }
   };
   TranspositionTable();
   ~TranspositionTable();
   TranspositionTable(const TranspositionTable& transpositionTable) = delete;
   TranspositionTable(TranspositionTable&& transpositionTable) = delete;
   Entry& operator[](BoardHash::Hash hash);
   const Entry& operator[](BoardHash::Hash hash) const;
   void reset();
private:
   static constexpr std::size_t ENTRIES_COUNT
      = std::bit_floor(Size / sizeof(Entry));
   Entry* m_entries;
};