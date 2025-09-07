#pragma once

#include <string_view>
#include <cstddef>

class WordIterator
{
public:
   WordIterator(std::string_view string);
   bool next();
   std::string_view getWord() const;
   std::string_view getRest() const;
private:
   std::string_view m_string, m_word;
   std::size_t m_size {}, m_pos {};
   void skipSpaces();
};