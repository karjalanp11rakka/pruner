#include <algorithm>

#include <transpositionTable.hpp>

template<TranspositionTableSize Size>
TranspositionTable<Size>::TranspositionTable()
{
   m_entries = new Entry[ENTRIES_COUNT]();
}
template<TranspositionTableSize Size>
TranspositionTable<Size>::~TranspositionTable()
{
   delete[] m_entries; 
}
template<TranspositionTableSize Size>
TranspositionTable<Size>::Entry& TranspositionTable<Size>::operator[](
   BoardHash::Hash hash)
{
   return m_entries[hash & (ENTRIES_COUNT - 1)];
}
template<TranspositionTableSize Size>
const TranspositionTable<Size>::Entry& TranspositionTable<Size>::operator[](
   BoardHash::Hash hash) const
{
   return m_entries[hash & (ENTRIES_COUNT - 1)];
}
template<TranspositionTableSize Size>
void TranspositionTable<Size>::reset()
{
   std::fill_n(m_entries, ENTRIES_COUNT, Entry {});
}
// template class TranspositionTable<size16MB>;
// template class TranspositionTable<size32MB>;
template class TranspositionTable<size64MB>;
// template class TranspositionTable<size128MB>;
// template class TranspositionTable<size256MB>;
// template class TranspositionTable<size512MB>;
// template class TranspositionTable<size1GB>;
// template class TranspositionTable<size2GB>;