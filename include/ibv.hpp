#pragma once

#include <cstdint>
#include <limits>

namespace ibv
{
using Score = std::int32_t;
enum class Type
{
   exact,
   lowerBound,
   upperBound
};
inline constexpr Score MIN = (std::numeric_limits<Score>::lowest() / 2) & ~3,
   MAX = -MIN;
inline constexpr Score MATE = MAX - 4;
inline constexpr Score MATE_CUTOFF = MATE - 200;
Score forceExact(Score x);
Score forceLowerBound(Score x);
Score forceUpperBound(Score x);
Type getType(Score score);
}