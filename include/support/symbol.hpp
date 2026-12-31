#ifndef SYMBOL_HPP_
#define SYMBOL_HPP_

#include <map>
#include <optional>
#include <string>
#include <utility>

#include "ast/ast.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

struct SymbolEntry {
  std::string id;
  NonNullUniquePtr<Type> type;
  /// @brief The value, when this symbol is an enumeration constant.
  std::optional<int> enum_const_value;
  const VarDeclNode* VITAMINC_NULLABLE decl_ref = nullptr;

  /// @brief Whether the symbol has a definition.
  bool has_definition;
  Linkage linkage = Linkage::kNone;

  SymbolEntry(const DeclNode& decl, bool has_definition = false)
      : id{decl.id},
        type{decl.type->Clone()},
        decl_ref{dynamic_cast<const VarDeclNode*>(&decl)},
        has_definition{has_definition},
        linkage{decl.linkage} {}

  SymbolEntry(std::string id, NonNullUniquePtr<Type> type)
      : id{std::move(id)}, type{std::move(type)}, has_definition{false} {}
};

struct TypeEntry {
  std::string id;
  NonNullUniquePtr<Type> type;
  bool has_definition;

  TypeEntry(DeclNode& decl, bool has_definition)
      : TypeEntry{decl.id, decl.type->Clone(), has_definition} {}

  TypeEntry(std::string id, NonNullUniquePtr<Type> type, bool has_definition)
      : id{std::move(id)},
        type{std::move(type)},
        has_definition{has_definition} {}
};

template <typename Entry>
class TableTemplate {
 public:
  /// @brief Adds the `entry` to the table if the `id` of the `entry` isn't
  /// already in the table.
  /// @returns The added entry if the `id` of the `entry` isn't
  /// already in the table; otherwise, the original entry.
  Entry* VITAMINC_NONNULL Add(NonNullUniquePtr<Entry> entry);
  /// @brief Probes the entry with the `id` from the table.
  /// @returns The entry with the `id` if it exists; otherwise, `nullptr`.
  Entry* VITAMINC_NULLABLE Probe(const std::string& id) const;

  const std::map<std::string, NonNullUniquePtr<Entry>>&
  entries()  // NOLINT(readability-identifier-naming)
      const noexcept {
    return entries_;
  }

 private:
  std::map<std::string, NonNullUniquePtr<Entry>> entries_{};
};

/// @brief Stores declared symbols.
using SymbolTable = TableTemplate<SymbolEntry>;
/// @brief Stores declared types, such as struct, union.
using TypeTable = TableTemplate<TypeEntry>;

#endif  // SYMBOL_HPP_
