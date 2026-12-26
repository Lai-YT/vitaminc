#include "support/symbol.hpp"

#include <map>
#include <string>
#include <utility>

#include "support/unique_ptr.hpp"

template <typename Entry>
Entry* TableTemplate<Entry>::Add(NonNullUniquePtr<Entry> entry) {
  const std::string& id = entry->id;
  if (!Probe(id)) {
    entries_.insert({id, std::move(entry)});
  }
  return entries_.at(id).get();
}

template <typename Entry>
Entry* TableTemplate<Entry>::Probe(const std::string& id) const {
  if (entries_.count(id)) {
    return entries_.at(id).get();
  }
  return nullptr;
}

template class TableTemplate<SymbolEntry>;
template class TableTemplate<TypeEntry>;
