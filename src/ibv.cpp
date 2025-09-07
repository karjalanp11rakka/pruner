#include <ibv.hpp>

namespace ibv
{
Score forceExact(Score score)
{
   return (score + 1) & ~3;
}
Score forceLowerBound(Score score)
{
   return forceExact(score) + 1;
}
Score forceUpperBound(Score score)
{
   return forceExact(score) - 1;
}
Type getType(Score score)
{
   using enum Type;
   switch(score & 3)
   {
   case 0:
      return exact;
   case 1:
      return lowerBound;
   case 3:
      return upperBound;
   }
}
}