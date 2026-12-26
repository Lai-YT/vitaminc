#include "support/scope.hpp"

#include <string>
#include <utility>
#include <vector>

#include "support/symbol.hpp"
#include "support/unique_ptr.hpp"

void ScopeStack::PushScope(ScopeKind kind) {
  if (should_merge_with_next_scope_) {
    if (scopes_.back().kind != kind) {
      throw ScopesOfDifferentKindIsNotMergeableError{""};
    }
    should_merge_with_next_scope_ = false;
    return;
  }
  scopes_.emplace_back(kind, MakeNonNullUniquePtr<SymbolTable>(),
                       MakeNonNullUniquePtr<TypeTable>());
}

void ScopeStack::PopScope() {
  ThrowIfNotInScope_();
  scopes_.pop_back();
  should_merge_with_next_scope_ = false;
}

ScopeKind ScopeStack::CurrentScopeKind() {
  ThrowIfNotInScope_();
  return scopes_.back().kind;
}

void ScopeStack::MergeWithNextScope() {
  ThrowIfNotInScope_();
  should_merge_with_next_scope_ = true;
}

template <typename Entry>
Entry* ScopeStack::AddEntry_(
    NonNullUniquePtr<Entry> entry, ScopeKind kind,
    NonNullUniquePtr<TableTemplate<Entry>> Scope::*table) {
  ThrowIfNotInScope_();
  for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
    if (it->kind == kind) {
      return ((*it).*table)->Add(std::move(entry));
    }
  }
  throw NotInSuchKindOfScopeError{""};
}

template <typename Entry>
Entry* ScopeStack::LookUpEntry_(
    const std::string& id,
    NonNullUniquePtr<TableTemplate<Entry>> Scope::*table) const {
  ThrowIfNotInScope_();
  // Iterates backward since we're using the container as a stack.
  for (auto it = scopes_.crbegin(); it != scopes_.crend(); ++it) {
    if (auto entry = ((*it).*table)->Probe(id)) {
      return entry;
    }
  }
  return nullptr;
}

template <typename Entry>
Entry* ScopeStack::ProbeEntry_(
    const std::string& id,
    NonNullUniquePtr<TableTemplate<Entry>> Scope::*table) const {
  ThrowIfNotInScope_();
  return (scopes_.back().*table)->Probe(id);
}

SymbolEntry* ScopeStack::AddSymbol(NonNullUniquePtr<SymbolEntry> entry,
                                   ScopeKind kind) {
  return AddEntry_<SymbolEntry>(std::move(entry), kind, &Scope::symbol_table);
}

SymbolEntry* ScopeStack::LookUpSymbol(const std::string& id) const {
  return LookUpEntry_<SymbolEntry>(id, &Scope::symbol_table);
}

SymbolEntry* ScopeStack::ProbeSymbol(const std::string& id) const {
  return ProbeEntry_<SymbolEntry>(id, &Scope::symbol_table);
}

TypeEntry* ScopeStack::AddType(NonNullUniquePtr<TypeEntry> entry,
                               ScopeKind kind) {
  return AddEntry_<TypeEntry>(std::move(entry), kind, &Scope::type_table);
}

TypeEntry* ScopeStack::LookUpType(const std::string& id) const {
  return LookUpEntry_<TypeEntry>(id, &Scope::type_table);
}

TypeEntry* ScopeStack::ProbeType(const std::string& id) const {
  return ProbeEntry_<TypeEntry>(id, &Scope::type_table);
}
