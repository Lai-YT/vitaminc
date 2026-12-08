#ifndef SYMBOL_HPP_
#define SYMBOL_HPP_

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "ast/ast.hpp"
#include "support/type.hpp"

struct SymbolEntry {
  std::string id;
  std::unique_ptr<Type> type;
  /// @brief The value, when this symbol is an enumeration constant.
  std::optional<int> enum_const_value;
  IdentifierReference id_ref;

  /// @brief Whether the symbol belongs to a function that is defined.
  bool is_function_definition;

  SymbolEntry(DeclNode& decl, bool is_function_definition = false)
      : id{decl.id},
        type{decl.type->Clone()},
        id_ref{std::cref(decl)},
        is_function_definition{is_function_definition} {}

  SymbolEntry(std::string id, std::unique_ptr<Type> type,
              BuiltinKind builtin_kind)
      : id{std::move(id)},
        type{std::move(type)},
        id_ref{builtin_kind},
        is_function_definition{false} {}
};

struct TypeEntry {
  std::string id;
  std::unique_ptr<Type> type;
  bool is_definition;

  TypeEntry(DeclNode& decl, bool is_definition)
      : id{decl.id}, type{decl.type->Clone()}, is_definition{is_definition} {}
};

template <typename Entry>
class TableTemplate {
 public:
  /// @brief Adds the `entry` to the table if the `id` of the `entry` isn't
  /// already in the table.
  /// @returns The added entry if the `id` of the `entry` isn't
  /// already in the table; otherwise, the original entry.
  std::shared_ptr<Entry> Add(std::unique_ptr<Entry> entry);
  /// @brief Probes the entry with the `id` from the table.
  /// @returns The entry with the `id` if it exists; otherwise, `nullptr`.
  std::shared_ptr<Entry> Probe(const std::string& id) const;

 private:
  std::map<std::string, std::shared_ptr<Entry>> entries_{};
};

/// @brief Stores declared symbols.
using SymbolTable = TableTemplate<SymbolEntry>;
/// @brief Stores declared types, such as struct, union.
using TypeTable = TableTemplate<TypeEntry>;

#endif  // SYMBOL_HPP_
