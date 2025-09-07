#include <cctype>

#include <wordIterator.hpp>

WordIterator::WordIterator(std::string_view string)
   : m_string(string), m_size(string.size())
{
   skipSpaces();
}
bool WordIterator::next()
{
   if(m_pos == m_size) return false;
   std::size_t end = m_pos;
   while(end < m_size && !std::isspace(m_string[end])) ++end;
   m_word = m_string.substr(m_pos, end - m_pos);
   m_pos = end;
   skipSpaces();
   return true;
}
std::string_view WordIterator::getWord() const
{
   return m_word;
}
std::string_view WordIterator::getRest() const
{
   return m_string.substr(m_pos);
}
void WordIterator::skipSpaces()
{
   while(m_pos < m_size && std::isspace(m_string[m_pos])) ++m_pos;
}