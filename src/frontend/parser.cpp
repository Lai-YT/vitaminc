#include "frontend/parser.hpp"

#include <fmt/core.h>

#include <algorithm>
#include <array>
#include <cassert>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "ast/ast.hpp"
#include "frontend/error.hpp"
#include "frontend/lexer.hpp"
#include "frontend/location.hpp"
#include "support/operator.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

namespace {

/// @brief Resolves `unknown_type` with `resolved_type`, forming a new type with
/// `resolved_type` as the inner type and `unknown_type` as the outer type,
/// wrapping `resolved_type`.
NonNullUniquePtr<Type> ResolveType(NonNullUniquePtr<Type> resolved_type,
                                   NonNullUniquePtr<Type> unknown_type) {
  if (unknown_type->Is<UnknownType>()) {
    return resolved_type;
  }
  if (const auto* ptr_type = unknown_type->As<PtrType>()) {
    resolved_type =
        ResolveType(std::move(resolved_type), ptr_type->base_type().Clone());
    return MakeNonNullUniquePtr<PtrType>(std::move(resolved_type));
  }
  if (const auto* arr_type = unknown_type->As<ArrType>()) {
    resolved_type =
        ResolveType(std::move(resolved_type), arr_type->element_type().Clone());
    if (const auto* expr_arr = arr_type->As<ExprBoundArrType>()) {
      return MakeNonNullUniquePtr<ExprBoundArrType>(std::move(resolved_type),
                                                    expr_arr->len_expr());
    }
    assert(!arr_type->As<ConstBoundArrType>() &&
           "unexpected constant-bound array before type checking");
    return MakeNonNullUniquePtr<UnboundedArrType>(std::move(resolved_type));
  }
  if (const auto* func_type = unknown_type->As<FuncType>()) {
    resolved_type =
        ResolveType(std::move(resolved_type), func_type->return_type().Clone());
    auto param_types = std::vector<NonNullUniquePtr<Type>>{};
    for (const auto& param : func_type->param_types()) {
      param_types.push_back(param->Clone());
    }
    return MakeNonNullUniquePtr<FuncType>(std::move(resolved_type),
                                          std::move(param_types),
                                          func_type->IsVariadic());
  }
  assert(false);
}

std::vector<NonNullUniquePtr<Type>> CloneParamTypes(
    const std::vector<NonNullUniquePtr<ParamNode>>& params) {
  auto param_types = std::vector<NonNullUniquePtr<Type>>{};
  param_types.reserve(params.size());
  for (const auto& param : params) {
    param_types.push_back(param->type->Clone());
  }
  return param_types;
}

bool IsDeclarationSpecifierStart(const Token& tok) {
  static auto decl_specs = std::array{
      "void",   "int",    "long",  "short", "char",   "unsigned",
      "signed", "struct", "union", "enum",  "extern", "static",
  };
  return tok.kind == TokenKind::kKeyword &&
         std::find(decl_specs.begin(), decl_specs.end(), tok.lex) !=
             decl_specs.end();
}

bool IsAbstractDeclaratorStart(const Token& tok) {
  return tok.lex == "*" || tok.lex == "(" || tok.lex == "[";
}

}  // namespace

NonNullUniquePtr<TransUnitNode> Parser::Parse() {
  return TranslationUnit_();
}

const Token& Parser::Peek_(std::size_t offset) {
  while (token_buffer_.size() <= offset) {
    token_buffer_.push_back(lexer_.NextToken());
  }
  return token_buffer_[offset];
}

Token Parser::Consume_() {
  if (token_buffer_.empty()) {
    return lexer_.NextToken();
  }
  Token tok = std::move(token_buffer_.front());
  token_buffer_.pop_front();
  return tok;
}

bool Parser::Check_(std::string_view lex) {
  return Peek_().lex == lex;
}

bool Parser::Match_(std::string_view lex) {
  if (Check_(lex)) {
    Consume_();
    return true;
  }
  return false;
}

Token Parser::Expect_(std::string_view lex) {
  const auto& tok = Peek_();
  if (tok.lex != lex) {
    ErrorToken_(tok, fmt::format("expected '{}'", lex));
  }
  return Consume_();
}

Token Parser::ExpectId_() {
  const auto& tok = Peek_();
  if (tok.kind != TokenKind::kIdentifier) {
    ErrorToken_(tok, "expected an identifier");
  }
  return Consume_();
}

Token Parser::ExpectNum_() {
  const auto& tok = Peek_();
  if (tok.kind != TokenKind::kNumber) {
    ErrorToken_(tok, "expected a number");
  }
  return Consume_();
}

// trans_unit = external_decl*
NonNullUniquePtr<TransUnitNode> Parser::TranslationUnit_() {
  auto extern_decls = std::vector<NonNullUniquePtr<ExternDeclNode>>{};
  while (Peek_().kind != TokenKind::kEOF) {
    extern_decls.push_back(ExternalDecl_());
  }
  return MakeNonNullUniquePtr<TransUnitNode>(Location::Invalid(),
                                             std::move(extern_decls));
}

// external_decl =
//    declaration_specifiers
//    (";" |
//     declarator ("{" compound_stmt |
//                 init_declarator_initializer ("," init_declarator)* ";"))
NonNullUniquePtr<ExternDeclNode> Parser::ExternalDecl_() {
  const auto start_loc = Peek_().loc;
  auto decl_spec = DeclarationSpecifiers_();

  if (Match_(";")) {
    return MakeNonNullUniquePtr<ExternDeclNode>(
        start_loc, BuildDeclStmt_(start_loc, std::move(decl_spec), {}));
  }

  auto decl = Declarator_();

  const auto lbrace_loc = Peek_().loc;
  // Is a function definition.
  if (Match_("{")) {
    auto* func_decl = dynamic_cast<FuncDeclNode*>(decl.get());
    if (!func_decl) {
      ErrorToken_(Peek_(), "expected function declarator before '{'");
    }
    auto body = CompoundStmt_(lbrace_loc);
    auto base_type = ExtractDeclaredType_(decl_spec.type_spec);
    const auto* func_type = func_decl->type->As<FuncType>();
    assert(func_type);
    auto resolved_return_type =
        ResolveType(std::move(base_type), func_type->return_type().Clone());
    auto param_types = std::vector<NonNullUniquePtr<Type>>{};
    for (const auto& param : func_type->param_types()) {
      param_types.push_back(param->Clone());
    }
    auto resolved_type = MakeNonNullUniquePtr<FuncType>(
        std::move(resolved_return_type), std::move(param_types),
        func_type->IsVariadic());
    auto func_def = MakeNonNullUniquePtr<FuncDeclNode>(
        func_decl->loc, std::move(func_decl->id),
        std::move(func_decl->parameters), std::move(resolved_type),
        std::move(body));
    func_def->storage_class = decl_spec.storage_class;
    return MakeNonNullUniquePtr<ExternDeclNode>(start_loc, std::move(func_def));
  }
  // Is a declaration.
  auto init_decl_list = std::vector<InitDeclarator>{};
  init_decl_list.push_back({std::move(decl), InitDeclaratorInitializer_()});
  while (Match_(",")) {
    init_decl_list.push_back(InitDeclarator_());
  }
  Expect_(";");

  return MakeNonNullUniquePtr<ExternDeclNode>(
      start_loc, BuildDeclStmt_(start_loc, std::move(decl_spec),
                                std::move(init_decl_list)));
}

// decl = declaration_specifiers init_declarator_list_opt ";"
NonNullUniquePtr<DeclStmtNode> Parser::Declaration_() {
  const auto start_loc = Peek_().loc;
  auto decl_specifiers = DeclarationSpecifiers_();
  auto init_decl_list = std::vector<InitDeclarator>{};
  if (!Check_(";")) {
    do {
      init_decl_list.push_back(InitDeclarator_());
    } while (Match_(","));
  }
  Expect_(";");
  return BuildDeclStmt_(start_loc, std::move(decl_specifiers),
                        std::move(init_decl_list));
}

NonNullUniquePtr<DeclStmtNode> Parser::BuildDeclStmt_(
    Location loc, DeclSpec decl_specifiers,
    std::vector<InitDeclarator> init_decl_list) {
  // A single declaration may declare multiple identifiers.
  auto decl_list = std::vector<NonNullUniquePtr<DeclNode>>{};
  if (auto* type =
          std::get_if<NonNullUniquePtr<Type>>(&decl_specifiers.type_spec)) {
    if (init_decl_list.empty()) {
      // A stand-alone type that doesn't declare any identifier, e.g., `int;`.
      // 6.7 A declaration shall declare at least a declarator (other than the
      // parameters of a function or the members of a structure or union), a
      // tag, or the members of an enumeration.
      ErrorAt_(loc, "declaration does not declare anything");
    }
    for (auto& init_declarator : init_decl_list) {
      auto& init_decl = init_declarator.decl;
      init_decl->type =
          ResolveType((*type)->Clone(), std::move(init_decl->type));
      init_decl->storage_class = decl_specifiers.storage_class;
      ApplyInitializer_(init_declarator);
      decl_list.push_back(std::move(init_decl));
    }
  } else {
    // A struct, union, or enum specifier was parsed.
    auto& decl =
        std::get<NonNullUniquePtr<DeclNode>>(decl_specifiers.type_spec);
    const bool is_enum = !!dynamic_cast<const EnumDeclNode*>(decl.get());

    // 6.7 A declaration shall declare at least a declarator (other than the
    // parameters of a function or the members of a structure or union), a tag,
    // or the members of an enumeration.
    if (decl->IsUnnamed() && !is_enum && init_decl_list.empty()) {
      ErrorAt_(loc, "unnamed struct/union does not define anything");
    }

    for (auto& init_declarator : init_decl_list) {
      auto& init_decl = init_declarator.decl;
      init_decl->type =
          ResolveType(decl->type->Clone(), std::move(init_decl->type));
      init_decl->storage_class = decl_specifiers.storage_class;
      ApplyInitializer_(init_declarator);
      decl_list.push_back(std::move(init_decl));
    }

    const auto* record_decl = dynamic_cast<const RecordDeclNode*>(decl.get());
    const bool is_forward_decl =
        record_decl && !record_decl->IsDefinition() && init_decl_list.empty();
    // Emit type definitions and stand-alone forward declarations (`struct S;`),
    // but not tag references in variable declarations (`struct S x;`).
    if (is_enum || (record_decl && record_decl->IsDefinition()) ||
        is_forward_decl) {
      // Insert the type declaration before any variable declarations.
      decl_list.insert(decl_list.begin(), std::move(decl));
    }
  }
  return MakeNonNullUniquePtr<DeclStmtNode>(loc, std::move(decl_list));
}

// declaration_specifiers = (extern | static | auto | register) type_specifier
/* TODO: type qualifier, function specifier */
Parser::DeclSpec Parser::DeclarationSpecifiers_() {
  auto storage_class = StorageClass::kNone;
  if (Match_("extern")) {
    storage_class = StorageClass::kExtern;
  } else if (Match_("static")) {
    storage_class = StorageClass::kStatic;
  }
  // NOTE: `auto` has no effect on storage duration or linkage, while
  // `register` suggests register storage but does not require it.
  // Both are ignored.
  (void)Match_("auto");
  (void)Match_("register");

  auto type_spec = TypeSpecifier_();

  return {std::move(type_spec), storage_class};
}

// type_specifier =
//     ("void" | "char" | "short" | "int" | "long" | "signed" | "unsigned")+
//   | struct_or_union_specifier | enum_specifier
Parser::TypeSpec Parser::TypeSpecifier_() {
  enum : std::uint16_t {
    kVoid = 1u << 0,
    kChar = 1u << 2,
    kInt = 1u << 4,
    kLong = 1u << 6,
    kSigned = 1u << 8,
    kUnsigned = 1u << 9,
    kShort = 1u << 10,
  };

  std::uint16_t specifiers = 0;
  Token first_tok = Peek_();

  while (true) {
    if (Match_("void")) {
      specifiers += kVoid;
    } else if (Match_("char")) {
      specifiers += kChar;
    } else if (Match_("int")) {
      specifiers += kInt;
    } else if (Match_("long")) {
      specifiers += kLong;
    } else if (Match_("short")) {
      specifiers += kShort;
    } else if (Match_("signed")) {
      specifiers |= kSigned;
    } else if (Match_("unsigned")) {
      specifiers |= kUnsigned;
    } else {
      break;
    }
  }

  switch (specifiers) {
    case 0:
      break;

    case kVoid:
      return MakeNonNullUniquePtr<VoidType>();

    case kChar:
    case kSigned + kChar:
      return MakeNonNullUniquePtr<CharType>();

    case kUnsigned + kChar:
      return MakeNonNullUniquePtr<UCharType>();

    case kInt:
    case kSigned:
    case kSigned + kInt:
      return MakeNonNullUniquePtr<IntType>();

    case kUnsigned:
    case kUnsigned + kInt:
      return MakeNonNullUniquePtr<UIntType>();

    case kShort:
    case kShort + kInt:
    case kSigned + kShort:
    case kSigned + kShort + kInt:
      return MakeNonNullUniquePtr<ShortType>();

    case kUnsigned + kShort:
    case kUnsigned + kShort + kInt:
      return MakeNonNullUniquePtr<UShortType>();

    case kLong:
    case kLong + kInt:
    case kSigned + kLong:
    case kSigned + kLong + kInt:
      return MakeNonNullUniquePtr<LongType>();

    case kUnsigned + kLong:
    case kUnsigned + kLong + kInt:
      return MakeNonNullUniquePtr<ULongType>();

    case kLong + kLong:
    case kLong + kLong + kInt:
    case kSigned + kLong + kLong:
    case kSigned + kLong + kLong + kInt:
      return MakeNonNullUniquePtr<LongLongType>();

    case kUnsigned + kLong + kLong:
    case kUnsigned + kLong + kLong + kInt:
      return MakeNonNullUniquePtr<ULongLongType>();

    default:
      ErrorToken_(first_tok, "invalid type specifier");
  }

  if (Check_("struct") || Check_("union")) {
    return StructOrUnionSpecifier_();
  }
  if (Check_("enum")) {
    return EnumSpecifier_();
  }
  ErrorToken_(Peek_(), "expected a type specifier");
}

// struct_or_union_specifier =
//    ("struct" | "union")
//    (id ("{" struct_declaration_list)? | "{" struct_declaration_list)
NonNullUniquePtr<RecordDeclNode> Parser::StructOrUnionSpecifier_() {
  const Token kw = Consume_();
  const bool is_struct = (kw.lex == "struct");

  auto loc =
      Location{kw.loc.line, kw.loc.column + static_cast<int>(kw.lex.size())};
  auto type_id = std::string{};
  if (Peek_().kind == TokenKind::kIdentifier) {
    const Token id_tok = Consume_();
    loc = id_tok.loc;
    type_id = id_tok.lex;
  }

  auto members = std::vector<NonNullUniquePtr<DeclNode>>{};
  auto fields = std::vector<NonNullUniquePtr<Field>>{};
  const bool is_definition = Match_("{");
  if (is_definition) {
    members = StructDeclarationList_();
    for (const auto& member : members) {
      if (const auto* field =
              dynamic_cast<const FieldDeclNode*>(member.get())) {
        fields.push_back(
            MakeNonNullUniquePtr<Field>(field->id, field->type->Clone()));
      }
    }
  } else if (type_id.empty()) {
    ErrorToken_(Peek_(), "expected identifier or '{'");
  }

  NonNullUniquePtr<Type> type =
      is_struct ? NonNullUniquePtr<Type>{MakeNonNullUniquePtr<StructType>(
                      type_id, std::move(fields))}
                : NonNullUniquePtr<Type>{MakeNonNullUniquePtr<UnionType>(
                      type_id, std::move(fields))};
  return MakeNonNullUniquePtr<RecordDeclNode>(
      loc, std::move(type_id), std::move(type), std::move(members),
      is_definition);
}

// struct_declaration_list = struct_declaration+ "}"
std::vector<NonNullUniquePtr<DeclNode>> Parser::StructDeclarationList_() {
  auto members = std::vector<NonNullUniquePtr<DeclNode>>{};
  do {
    auto decl_members = StructDeclaration_();
    for (auto& member : decl_members) {
      members.push_back(std::move(member));
    }
  } while (!Check_("}") && Peek_().kind != TokenKind::kEOF);
  Expect_("}");
  return members;
}

// struct_declaration = specifier_qualifier_list struct_declarator_list ";"
std::vector<NonNullUniquePtr<DeclNode>> Parser::StructDeclaration_() {
  auto type_spec = TypeSpecifier_();
  auto type = ExtractDeclaredType_(type_spec);
  auto members = std::vector<NonNullUniquePtr<DeclNode>>{};

  if (auto* nested_decl = std::get_if<NonNullUniquePtr<DeclNode>>(&type_spec)) {
    const auto* record_decl =
        dynamic_cast<const RecordDeclNode*>(nested_decl->get());
    const bool is_record_definition =
        record_decl && record_decl->IsDefinition();
    const bool is_enum_definition =
        !!dynamic_cast<const EnumDeclNode*>(nested_decl->get());
    if (is_record_definition || is_enum_definition) {
      members.push_back(std::move(*nested_decl));
    }
  }

  do {
    // The following form is syntatically invalid by the standard:
    //
    // struct Outer { struct Inner { ... }; struct Inner i; };
    //                                    ^ expected identifer
    //
    // The struct declaration must have a declarator.
    auto decl = Declarator_();
    auto resolved_type = ResolveType(type->Clone(), std::move(decl->type));
    members.emplace_back(MakeNonNullUniquePtr<FieldDeclNode>(
        decl->loc, std::move(decl->id), std::move(resolved_type)));
  } while (Match_(","));
  Expect_(";");
  return members;
}

NonNullUniquePtr<Type> Parser::ExtractDeclaredType_(
    const TypeSpec& type_spec) const {
  return std::visit(
      [](const auto& ts) {
        if constexpr (std::is_same_v<std::decay_t<decltype(ts)>,
                                     NonNullUniquePtr<Type>>) {
          return ts->Clone();
        } else {
          return ts->type->Clone();
        }
      },
      type_spec);
}

// specifier_qualifier_list = type_specifier
NonNullUniquePtr<Type> Parser::SpecifierQualifierList_() {
  auto spec = TypeSpecifier_();
  return ExtractDeclaredType_(spec);
}

// enum_specifier =
//    "enum" (id ("{" enumerator_list)? | "{" enumerator_list)
Parser::TypeSpec Parser::EnumSpecifier_() {
  const Token kw = Consume_();  // "enum"
  auto loc =
      Location{kw.loc.line, kw.loc.column + static_cast<int>(kw.lex.size())};
  auto type_id = std::string{};
  if (Peek_().kind == TokenKind::kIdentifier) {
    const Token id_tok = Consume_();
    loc = id_tok.loc;
    type_id = id_tok.lex;
  }

  if (Match_("{")) {
    auto type = MakeNonNullUniquePtr<EnumType>(type_id);
    auto enum_list = EnumeratorList_();
    return MakeNonNullUniquePtr<EnumDeclNode>(
        loc, std::move(type_id), std::move(type), std::move(enum_list));
  }

  if (type_id.empty()) {
    ErrorToken_(Peek_(), "expected identifier or '{'");
  }
  return MakeNonNullUniquePtr<EnumType>(std::move(type_id));
}

// enumerator_list = enumerator ("," enumerator)* ","? "}"
std::vector<NonNullUniquePtr<EnumConstDeclNode>> Parser::EnumeratorList_() {
  auto enum_list = std::vector<NonNullUniquePtr<EnumConstDeclNode>>{};
  while (true) {
    enum_list.push_back(Enumerator_());
    if (!Match_(",") || Check_("}")) {
      break;
    }
  }
  Expect_("}");
  return enum_list;
}

// enumerator = id ("=" const_expr)?
NonNullUniquePtr<EnumConstDeclNode> Parser::Enumerator_() {
  const Token id = ExpectId_();
  auto enum_const = MakeNonNullUniquePtr<EnumConstDeclNode>(id.loc, id.lex);
  if (Match_("=")) {
    enum_const->val_expr = ConstExpr_();
  }
  return enum_const;
}

// init_declarator = declarator init_declarator_initializer
Parser::InitDeclarator Parser::InitDeclarator_() {
  auto decl = Declarator_();
  return {std::move(decl), InitDeclaratorInitializer_()};
}

// init_declarator_initializer = ("=" initializer)?
NullableUniquePtr<ExprNode> Parser::InitDeclaratorInitializer_() {
  if (!Match_("=")) {
    return nullptr;
  }
  return Initializer_();
}

void Parser::ApplyInitializer_(InitDeclarator& init_declarator) const {
  if (!init_declarator.initializer) {
    return;
  }

  auto& decl = init_declarator.decl;

  if (auto* var_decl = dynamic_cast<VarDeclNode*>(decl.get())) {
    var_decl->init = std::move(init_declarator.initializer);
  } else {
    ErrorAt_(init_declarator.initializer->loc, "invalid initializer");
  }
  // Is moved.
  init_declarator.initializer.reset();
}

// declarator = pointer_opt direct_declarator
/* A declarator declares an identifier, and may be followed by a single
   dimension of an array, or the parameters of a function.
   Furthermore,
   (1) if the declared identifier is a function, it doesn't contain the return
   type;
   (2) if it's a pointer, it doesn't contain the base type;
   (3) if it's an array, it doesn't contain the element type; etc. */
NonNullUniquePtr<DeclNode> Parser::Declarator_() {
  const int ptr_count = PointerOpt_();
  auto decl = DirectDeclarator_();
  for (int i = 0; i < ptr_count; ++i) {
    auto unknown_ptr_type =
        MakeNonNullUniquePtr<PtrType>(MakeNonNullUniquePtr<UnknownType>());
    decl->type =
        ResolveType(std::move(unknown_ptr_type), std::move(decl->type));
  }
  return decl;
}

// direct_declarator =
//    (id | "(" declarator ")") ("[" num? "]" | "(" parameter_type_list_opt)*
/* TODO: identifier list */
/* The identifier may be a type name. */
/* TODO: direct declarator ( identifier list ) */
NonNullUniquePtr<DeclNode> Parser::DirectDeclarator_() {
  auto id_or_declarator = [&]() -> NonNullUniquePtr<DeclNode> {
    if (Match_("(")) {
      auto decl = Declarator_();
      Expect_(")");
      return decl;
    }
    const Token id = ExpectId_();
    auto decl = MakeNonNullUniquePtr<VarDeclNode>(
        id.loc, id.lex, MakeNonNullUniquePtr<UnknownType>());
    return decl;
  };

  auto decl = id_or_declarator();

  while (Check_("[") || Check_("(")) {
    if (Match_("[")) {
      auto arr_type = ParseArrayType_();
      auto type = ResolveType(std::move(arr_type), std::move(decl->type));
      decl->type = std::move(type);
    } else if (Match_("(")) {
      auto param_list = ParameterTypeListOpt_();
      auto func_type = MakeNonNullUniquePtr<FuncType>(
          MakeNonNullUniquePtr<UnknownType>(),
          CloneParamTypes(param_list.params), param_list.is_variadic);

      auto type = ResolveType(std::move(func_type), std::move(decl->type));

      // A function declaration must have a function type at its outermost
      // level.
      if (type->Is<FuncType>()) {
        decl = MakeNonNullUniquePtr<FuncDeclNode>(
            decl->loc, std::move(decl->id), std::move(param_list.params),
            std::move(type), nullptr);
      } else {
        decl->type = std::move(type);
      }
    }
  }
  return decl;
}

NonNullUniquePtr<ArrType> Parser::ParseArrayType_() {
  if (Match_("]")) {
    return MakeNonNullUniquePtr<UnboundedArrType>(
        MakeNonNullUniquePtr<UnknownType>());
  }
  NullableUniquePtr<ExprNode> len_expr = AssignExpr_();
  Expect_("]");
  return MakeNonNullUniquePtr<ExprBoundArrType>(
      MakeNonNullUniquePtr<UnknownType>(),
      std::shared_ptr<ExprNode>{std::move(len_expr)});
}

// pointer_opt = "*"*
int Parser::PointerOpt_() {
  int count = 0;
  while (Match_("*")) {
    ++count;
  }
  return count;
}

// parameter_type_list_opt = ")" | parameter_type_list ")"
Parser::ParameterList Parser::ParameterTypeListOpt_() {
  if (Match_(")")) {
    return ParameterList{{}, false};
  }
  auto list = ParameterTypeList_();
  Expect_(")");
  return list;
}

// parameter_type_list =
//    parameter_declaration ("," parameter_declaration)* ("," "...")?
Parser::ParameterList Parser::ParameterTypeList_() {
  ParameterList list;
  list.params.push_back(ParameterDeclaration_());
  while (Match_(",")) {
    if (Match_("...")) {
      list.is_variadic = true;
      break;
    }
    list.params.push_back(ParameterDeclaration_());
  }
  // 6.7.5.3 The special case of an unnamed parameter of type void as the only
  // item in the list specifies that the function has no parameters.
  if (list.params.size() == 1 && list.params.front()->type->Is<VoidType>() &&
      list.params.front()->IsUnnamed() && !list.is_variadic) {
    list.params.clear();
  }
  return list;
}

// parameter_declaration =
//    declaration_specifiers (declarator | abstract_declarator_opt)
NonNullUniquePtr<ParamNode> Parser::ParameterDeclaration_() {
  const auto spec_loc = Peek_().loc;
  auto decl_spec = DeclarationSpecifiers_();
  auto base_type = ExtractDeclaredType_(decl_spec.type_spec);

  // Determine whether this parameter has a named declarator or an abstract
  // declarator (or none).
  if (Check_(",") || Check_(")")) {
    auto param =
        MakeNonNullUniquePtr<ParamNode>(spec_loc, "", std::move(base_type));
    param->storage_class = decl_spec.storage_class;
    return param;
  }

  // Scan ahead past '*', '(' to see if an identifier appears at the core.
  std::size_t idx = 0;
  bool has_id = false;
  while (true) {
    const auto& tok = Peek_(idx);
    if (tok.lex == "*") {
      ++idx;
    } else if (tok.lex == "(") {
      const auto& next = Peek_(idx + 1);
      if (next.lex == ")" || next.lex == "..." ||
          IsDeclarationSpecifierStart(next)) {
        // Function parameter list of an abstract declarator.
        has_id = false;
        break;
      }
      ++idx;
    } else {
      has_id = (tok.kind == TokenKind::kIdentifier);
      break;
    }
  }

  if (has_id) {
    auto decl = Declarator_();
    auto resolved_type =
        ResolveType(std::move(base_type), std::move(decl->type));
    auto param = MakeNonNullUniquePtr<ParamNode>(decl->loc, std::move(decl->id),
                                                 std::move(resolved_type));
    param->storage_class = decl_spec.storage_class;
    return param;
  }

  auto abs_type = AbstractDeclaratorOpt_();
  auto param = MakeNonNullUniquePtr<ParamNode>(
      spec_loc, "", ResolveType(std::move(base_type), std::move(abs_type)));
  param->storage_class = decl_spec.storage_class;
  return param;
}

// type_name = specifier_qualifier_list abstract_declarator_opt
NonNullUniquePtr<Type> Parser::TypeName_() {
  auto spec_type = SpecifierQualifierList_();
  auto abs_type = AbstractDeclaratorOpt_();
  return ResolveType(std::move(spec_type), std::move(abs_type));
}

// abstract_declarator_opt = abstract_declarator?
NonNullUniquePtr<Type> Parser::AbstractDeclaratorOpt_() {
  if (IsAbstractDeclaratorStart(Peek_())) {
    return AbstractDeclarator_();
  }
  return MakeNonNullUniquePtr<UnknownType>();
}

// abstract_declarator = "*"* direct_abstract_declarator | "*"+
NonNullUniquePtr<Type> Parser::AbstractDeclarator_() {
  const int ptr_count = PointerOpt_();
  auto type = (Check_("(") || Check_("["))
                  ? DirectAbstractDeclarator_()
                  : MakeNonNullUniquePtr<UnknownType>();
  for (int i = 0; i < ptr_count; ++i) {
    type = MakeNonNullUniquePtr<PtrType>(std::move(type));
  }
  return type;
}

// direct_abstract_declarator = ("(" abstract_declarator ")")? ("[" num? "]" |
//    "(" parameter_type_list_opt)*
NonNullUniquePtr<Type> Parser::DirectAbstractDeclarator_() {
  NonNullUniquePtr<Type> type = MakeNonNullUniquePtr<UnknownType>();

  if (Check_("(") && IsAbstractDeclaratorStart(Peek_(1))) {
    Consume_();  // "("
    type = AbstractDeclarator_();
    Expect_(")");
  }

  while (Check_("[") || Check_("(")) {
    if (Match_("[")) {
      auto arr_type = ParseArrayType_();
      type = ResolveType(std::move(arr_type), std::move(type));
    } else if (Match_("(")) {
      auto param_list = ParameterTypeListOpt_();
      auto func_type = MakeNonNullUniquePtr<FuncType>(
          MakeNonNullUniquePtr<UnknownType>(),
          CloneParamTypes(param_list.params), param_list.is_variadic);
      type = ResolveType(std::move(func_type), std::move(type));
    }
  }
  return type;
}

// initializer = "{" initializer_list
//             | assign_expr
NonNullUniquePtr<ExprNode> Parser::Initializer_() {
  if (Check_("{")) {
    auto lbrace = Consume_();
    auto list = InitializerList_(lbrace.loc);
    return list;
  }
  return AssignExpr_();
}

// initializer_list = initializer ("," initializer)* ","? "}"
NonNullUniquePtr<InitListExprNode> Parser::InitializerList_(Location lbrace) {
  auto list = std::vector<NonNullUniquePtr<ExprNode>>{};
  do {
    list.push_back(Initializer_());
  } while (Match_(",") && !Check_("}"));
  Expect_("}");
  return MakeNonNullUniquePtr<InitListExprNode>(lbrace, std::move(list));
}

// compound_stmt = (decl | stmt)* "}"
NonNullUniquePtr<CompoundStmtNode> Parser::CompoundStmt_(Location loc) {
  auto stmts = std::vector<NonNullUniquePtr<StmtNode>>{};
  while (!Check_("}") && Peek_().kind != TokenKind::kEOF) {
    if (IsDeclarationSpecifierStart(Peek_())) {
      stmts.emplace_back(Declaration_());
    } else {
      stmts.emplace_back(Stmt_());
    }
  }
  Expect_("}");
  return MakeNonNullUniquePtr<CompoundStmtNode>(loc, std::move(stmts));
}

// stmt = "{" compound_stmt
//      | "if" "(" expr ")" stmt ("else" stmt)?
//      | "switch" "(" expr ")" stmt
//      | "while" "(" expr ")" stmt
//      | "do" stmt "while" "(" expr ")" ";"
//      | "for" "(" loop_init expr_opt ";" expr_opt ")" stmt
//      | "return" expr? ";"
//      | "break" ";"
//      | "continue" ";"
//      | "goto" id ";"
//      | "case" const_expr ":" stmt
//      | "default" ":" stmt
//      | id ":" stmt
//      | expr_opt ";"
NonNullUniquePtr<StmtNode> Parser::Stmt_() {
  const auto lbrace_loc = Peek_().loc;
  if (Match_("{")) {
    return CompoundStmt_(lbrace_loc);
  }
  if (Check_("if")) {
    const Token kw = Consume_();
    Expect_("(");
    auto pred = Expr_();
    Expect_(")");
    auto then_stmt = Stmt_();
    auto else_stmt = NullableUniquePtr<StmtNode>{};
    if (Match_("else")) {
      else_stmt = Stmt_();
    }
    return MakeNonNullUniquePtr<IfStmtNode>(
        kw.loc, std::move(pred), std::move(then_stmt), std::move(else_stmt));
  }
  if (Check_("switch")) {
    const Token kw = Consume_();
    Expect_("(");
    auto ctrl = Expr_();
    Expect_(")");
    auto body = Stmt_();
    return MakeNonNullUniquePtr<SwitchStmtNode>(kw.loc, std::move(ctrl),
                                                std::move(body));
  }
  if (Check_("while")) {
    const Token kw = Consume_();
    Expect_("(");
    auto pred = Expr_();
    Expect_(")");
    auto body = Stmt_();
    return MakeNonNullUniquePtr<WhileStmtNode>(kw.loc, std::move(pred),
                                               std::move(body));
  }
  if (Check_("do")) {
    const Token kw = Consume_();
    auto body = Stmt_();
    Expect_("while");
    Expect_("(");
    auto pred = Expr_();
    Expect_(")");
    Expect_(";");
    return MakeNonNullUniquePtr<WhileStmtNode>(kw.loc, std::move(pred),
                                               std::move(body), true);
  }
  if (Check_("for")) {
    const Token kw = Consume_();
    Expect_("(");
    auto init = LoopInit_();
    auto cond = ExprOpt_();
    Expect_(";");
    auto step = ExprOpt_();
    Expect_(")");
    auto body = Stmt_();
    return MakeNonNullUniquePtr<ForStmtNode>(kw.loc, std::move(init),
                                             std::move(cond), std::move(step),
                                             std::move(body));
  }
  if (Check_("return")) {
    const Token kw = Consume_();
    auto expr = Check_(";") ? NullableUniquePtr<ExprNode>{nullptr} : Expr_();
    Expect_(";");
    return MakeNonNullUniquePtr<ReturnStmtNode>(kw.loc, std::move(expr));
  }
  if (Check_("break")) {
    const Token kw = Consume_();
    Expect_(";");
    return MakeNonNullUniquePtr<BreakStmtNode>(kw.loc);
  }
  if (Check_("continue")) {
    const Token kw = Consume_();
    Expect_(";");
    return MakeNonNullUniquePtr<ContinueStmtNode>(kw.loc);
  }
  if (Check_("goto")) {
    const Token kw = Consume_();
    const Token id = ExpectId_();
    Expect_(";");
    return MakeNonNullUniquePtr<GotoStmtNode>(kw.loc, id.lex);
  }
  if (Check_("case")) {
    const Token kw = Consume_();
    auto expr = ConstExpr_();
    Expect_(":");
    auto stmt = Stmt_();
    return MakeNonNullUniquePtr<CaseStmtNode>(kw.loc, std::move(expr),
                                              std::move(stmt));
  }
  if (Check_("default")) {
    const Token kw = Consume_();
    Expect_(":");
    auto stmt = Stmt_();
    return MakeNonNullUniquePtr<DefaultStmtNode>(kw.loc, std::move(stmt));
  }
  if (Peek_(0).kind == TokenKind::kIdentifier && Peek_(1).lex == ":") {
    const Token id = Consume_();
    Consume_();  // ":"
    auto stmt = Stmt_();
    return MakeNonNullUniquePtr<IdLabeledStmtNode>(id.loc, id.lex,
                                                   std::move(stmt));
  }

  const auto loc = Peek_().loc;
  auto expr = ExprOpt_();
  Expect_(";");
  return MakeNonNullUniquePtr<ExprStmtNode>(loc, std::move(expr));
}

// loop_init = decl | expr_opt ";"
NonNullUniquePtr<LoopInitNode> Parser::LoopInit_() {
  if (IsDeclarationSpecifierStart(Peek_())) {
    auto decl = Declaration_();
    const auto loc = decl->loc;
    return MakeNonNullUniquePtr<LoopInitNode>(loc, std::move(decl));
  }
  const auto loc = Peek_().loc;
  auto expr = ExprOpt_();
  Expect_(";");
  return MakeNonNullUniquePtr<LoopInitNode>(loc, std::move(expr));
}

// expr_opt = expr?
NonNullUniquePtr<ExprNode> Parser::ExprOpt_() {
  if (Check_(";") || Check_(")")) {
    return MakeNonNullUniquePtr<NullExprNode>(Peek_().loc);
  }
  return Expr_();
}

template <typename NextFn, typename MatchFn>
NonNullUniquePtr<ExprNode> Parser::ParseLeftAssocBinary_(NextFn next,
                                                         MatchFn match) {
  auto lhs = (this->*next)();
  while (auto op = match(Peek_().lex)) {
    const Token op_tok = Consume_();
    auto rhs = (this->*next)();
    lhs = MakeNonNullUniquePtr<BinaryExprNode>(op_tok.loc, *op, std::move(lhs),
                                               std::move(rhs));
  }
  return lhs;
}

// expr = assign_expr ("," assign_expr)*
NonNullUniquePtr<ExprNode> Parser::Expr_() {
  return ParseLeftAssocBinary_(
      &Parser::AssignExpr_,
      [](std::string_view lex) -> std::optional<BinaryOperator> {
        if (lex == ",") {
          return BinaryOperator::kComma;
        }
        return std::nullopt;
      });
}

// assign_expr = cond_expr ("=" assign_expr)?
NonNullUniquePtr<ExprNode> Parser::AssignExpr_() {
  auto lhs = CondExpr_();
  if (Check_("=")) {
    const Token op_tok = Consume_();
    auto rhs = AssignExpr_();
    return MakeNonNullUniquePtr<SimpleAssignmentExprNode>(
        op_tok.loc, std::move(lhs), std::move(rhs));
  }
  return lhs;
}

// cond_expr = logic_or_expr ("?" expr ":" cond_expr)?
NonNullUniquePtr<ExprNode> Parser::CondExpr_() {
  auto cond = LogicOrExpr_();
  if (Check_("?")) {
    const Token q_tok = Consume_();
    auto then_expr = Expr_();
    Expect_(":");
    auto else_expr = CondExpr_();
    return MakeNonNullUniquePtr<CondExprNode>(
        q_tok.loc, std::move(cond), std::move(then_expr), std::move(else_expr));
  }
  return cond;
}

// const_expr = cond_expr
NonNullUniquePtr<ExprNode> Parser::ConstExpr_() {
  return CondExpr_();
}

// logic_or_expr = logic_and_expr ("||" logic_and_expr)*
NonNullUniquePtr<ExprNode> Parser::LogicOrExpr_() {
  return ParseLeftAssocBinary_(
      &Parser::LogicAndExpr_,
      [](std::string_view lex) -> std::optional<BinaryOperator> {
        if (lex == "||") {
          return BinaryOperator::kLor;
        }
        return std::nullopt;
      });
}

// logic_and_expr = inclusive_or_expr ("&&" inclusive_or_expr)*
NonNullUniquePtr<ExprNode> Parser::LogicAndExpr_() {
  return ParseLeftAssocBinary_(
      &Parser::InclusiveOrExpr_,
      [](std::string_view lex) -> std::optional<BinaryOperator> {
        if (lex == "&&") {
          return BinaryOperator::kLand;
        }
        return std::nullopt;
      });
}

// inclusive_or_expr = exclusive_or_expr ("|" exclusive_or_expr)*
NonNullUniquePtr<ExprNode> Parser::InclusiveOrExpr_() {
  return ParseLeftAssocBinary_(
      &Parser::ExclusiveOrExpr_,
      [](std::string_view lex) -> std::optional<BinaryOperator> {
        if (lex == "|") {
          return BinaryOperator::kOr;
        }
        return std::nullopt;
      });
}

// exclusive_or_expr = and_expr ("^" and_expr)*
NonNullUniquePtr<ExprNode> Parser::ExclusiveOrExpr_() {
  return ParseLeftAssocBinary_(
      &Parser::AndExpr_,
      [](std::string_view lex) -> std::optional<BinaryOperator> {
        if (lex == "^") {
          return BinaryOperator::kXor;
        }
        return std::nullopt;
      });
}

// and_expr = eq_expr ("&" eq_expr)*
NonNullUniquePtr<ExprNode> Parser::AndExpr_() {
  return ParseLeftAssocBinary_(
      &Parser::EqExpr_,
      [](std::string_view lex) -> std::optional<BinaryOperator> {
        if (lex == "&") {
          return BinaryOperator::kAnd;
        }
        return std::nullopt;
      });
}

// eq_expr = relational_expr (("==" | "!=") relational_expr)*
NonNullUniquePtr<ExprNode> Parser::EqExpr_() {
  return ParseLeftAssocBinary_(
      &Parser::RelationalExpr_,
      [](std::string_view lex) -> std::optional<BinaryOperator> {
        if (lex == "==") {
          return BinaryOperator::kEq;
        }
        if (lex == "!=") {
          return BinaryOperator::kNeq;
        }
        return std::nullopt;
      });
}

// relational_expr = shift_expr ((">" | "<" | ">=" | "<=") shift_expr)*
NonNullUniquePtr<ExprNode> Parser::RelationalExpr_() {
  return ParseLeftAssocBinary_(
      &Parser::ShiftExpr_,
      [](std::string_view lex) -> std::optional<BinaryOperator> {
        if (lex == ">") {
          return BinaryOperator::kGt;
        }
        if (lex == "<") {
          return BinaryOperator::kLt;
        }
        if (lex == ">=") {
          return BinaryOperator::kGte;
        }
        if (lex == "<=") {
          return BinaryOperator::kLte;
        }
        return std::nullopt;
      });
}

// shift_expr = add_expr (("<<" | ">>") add_expr)*
NonNullUniquePtr<ExprNode> Parser::ShiftExpr_() {
  return ParseLeftAssocBinary_(
      &Parser::AddExpr_,
      [](std::string_view lex) -> std::optional<BinaryOperator> {
        if (lex == "<<") {
          return BinaryOperator::kShl;
        }
        if (lex == ">>") {
          return BinaryOperator::kShr;
        }
        return std::nullopt;
      });
}

// add_expr = mul_expr (("+" | "-") mul_expr)*
NonNullUniquePtr<ExprNode> Parser::AddExpr_() {
  return ParseLeftAssocBinary_(
      &Parser::MulExpr_,
      [](std::string_view lex) -> std::optional<BinaryOperator> {
        if (lex == "+") {
          return BinaryOperator::kAdd;
        }
        if (lex == "-") {
          return BinaryOperator::kSub;
        }
        return std::nullopt;
      });
}

// mul_expr = cast_expr (("*" | "/" | "%") cast_expr)*
NonNullUniquePtr<ExprNode> Parser::MulExpr_() {
  return ParseLeftAssocBinary_(
      &Parser::CastExpr_,
      [](std::string_view lex) -> std::optional<BinaryOperator> {
        if (lex == "*") {
          return BinaryOperator::kMul;
        }
        if (lex == "/") {
          return BinaryOperator::kDiv;
        }
        if (lex == "%") {
          return BinaryOperator::kMod;
        }
        return std::nullopt;
      });
}

// cast_expr = "(" type_name ")" cast_expr
//           | unary_expr
NonNullUniquePtr<ExprNode> Parser::CastExpr_() {
  if (Check_("(") && IsDeclarationSpecifierStart(Peek_(1))) {
    const Token lparen = Consume_();
    auto type = TypeName_();
    Expect_(")");
    return MakeNonNullUniquePtr<CastExprNode>(lparen.loc, std::move(type),
                                              CastExpr_());
  }
  return UnaryExpr_();
}

// unary_expr = ("++" | "--") unary_expr
//            | ("+" | "-" | "!" | "&" | "*" | "~") cast_expr
//            | "sizeof" "(" type_name ")"
//            | "sizeof" unary_expr
//            | postfix_expr
NonNullUniquePtr<ExprNode> Parser::UnaryExpr_() {
  if (Check_("++") || Check_("--")) {
    const Token op_tok = Consume_();
    const UnaryOperator op =
        op_tok.lex == "++" ? UnaryOperator::kIncr : UnaryOperator::kDecr;
    return MakeNonNullUniquePtr<UnaryExprNode>(op_tok.loc, op, UnaryExpr_());
  }

  auto match_unary_op =
      [](std::string_view lex) -> std::optional<UnaryOperator> {
    if (lex == "+") {
      return UnaryOperator::kPos;
    }
    if (lex == "-") {
      return UnaryOperator::kNeg;
    }
    if (lex == "!") {
      return UnaryOperator::kNot;
    }
    if (lex == "&") {
      return UnaryOperator::kAddr;
    }
    if (lex == "*") {
      return UnaryOperator::kDeref;
    }
    if (lex == "~") {
      return UnaryOperator::kBitComp;
    }
    return std::nullopt;
  };

  if (auto op = match_unary_op(Peek_().lex)) {
    const Token op_tok = Consume_();
    return MakeNonNullUniquePtr<UnaryExprNode>(op_tok.loc, *op, CastExpr_());
  }

  if (Check_("sizeof")) {
    const Token kw = Consume_();
    if (Check_("(") && IsDeclarationSpecifierStart(Peek_(1))) {
      Consume_();  // "("
      auto type = TypeName_();
      Expect_(")");
      return MakeNonNullUniquePtr<UnaryExprNode>(kw.loc, UnaryOperator::kSizeof,
                                                 std::move(type));
    }
    return MakeNonNullUniquePtr<UnaryExprNode>(kw.loc, UnaryOperator::kSizeof,
                                               UnaryExpr_());
  }

  return PostfixExpr_();
}

// postfix_expr =
//    primary_expr ("(" arg_list_opt | "[" expr "]" | "++" | "--" | "." id |
//    "->" id)*
NonNullUniquePtr<ExprNode> Parser::PostfixExpr_() {
  const auto start_loc = Peek_().loc;
  auto expr = PrimaryExpr_();
  while (true) {
    if (Match_("(")) {
      auto args = ArgListOpt_();
      expr = MakeNonNullUniquePtr<FuncCallExprNode>(start_loc, std::move(expr),
                                                    std::move(args));
    } else if (Match_("[")) {
      auto idx = Expr_();
      Expect_("]");
      expr = MakeNonNullUniquePtr<ArrSubExprNode>(start_loc, std::move(expr),
                                                  std::move(idx));
    } else if (Match_("++")) {
      expr = MakeNonNullUniquePtr<PostfixArithExprNode>(
          start_loc, PostfixOperator::kIncr, std::move(expr));
    } else if (Match_("--")) {
      expr = MakeNonNullUniquePtr<PostfixArithExprNode>(
          start_loc, PostfixOperator::kDecr, std::move(expr));
    } else if (Match_(".")) {
      const Token id = ExpectId_();
      expr = MakeNonNullUniquePtr<RecordMemExprNode>(
          start_loc, PostfixOperator::kDot, std::move(expr), id.lex);
    } else if (Match_("->")) {
      const Token id = ExpectId_();
      expr = MakeNonNullUniquePtr<RecordMemExprNode>(
          start_loc, PostfixOperator::kArrow, std::move(expr), id.lex);
    } else {
      break;
    }
  }
  return expr;
}

// primary_expr = id | num | string | "(" expr ")"
NonNullUniquePtr<ExprNode> Parser::PrimaryExpr_() {
  const auto& tok = Peek_();
  if (tok.kind == TokenKind::kIdentifier) {
    return Id_();
  }
  if (tok.kind == TokenKind::kNumber) {
    return Constant_();
  }
  if (tok.kind == TokenKind::kString) {
    return StringLiteral_();
  }
  if (Match_("(")) {
    auto expr = Expr_();
    Expect_(")");
    return expr;
  }
  ErrorToken_(tok, "expected an identifier, a number, a string, or '('");
}

NonNullUniquePtr<IdExprNode> Parser::Id_() {
  const Token id = ExpectId_();
  return MakeNonNullUniquePtr<IdExprNode>(id.loc, id.lex);
}

NonNullUniquePtr<ExprNode> Parser::Constant_() {
  const Token num = ExpectNum_();
  auto suffix = num.suffix;
  std::transform(suffix.begin(), suffix.end(), suffix.begin(), [](char ch) {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  });

  auto suffix_kind = IntegerSuffix::kNone;
  if (suffix == "u") {
    suffix_kind = IntegerSuffix::kUnsigned;
  } else if (suffix == "l") {
    suffix_kind = IntegerSuffix::kLong;
  } else if (suffix == "ul" || suffix == "lu") {
    suffix_kind = IntegerSuffix::kUnsignedLong;
  } else if (suffix == "ll") {
    suffix_kind = IntegerSuffix::kLongLong;
  } else if (suffix == "ull" || suffix == "llu") {
    suffix_kind = IntegerSuffix::kUnsignedLongLong;
  } else if (!suffix.empty()) {
    assert(false);
  }
  return MakeNonNullUniquePtr<IntConstExprNode>(num.loc, num.num, suffix_kind);
}

NonNullUniquePtr<ExprNode> Parser::StringLiteral_() {
  const Token first = Consume_();
  std::string val = first.str;
  // 5.1.1.2 Adjacent string literal tokens are concatenated.
  while (Peek_().kind == TokenKind::kString) {
    val += Consume_().str;
  }
  return MakeNonNullUniquePtr<StrLiteralExprNode>(first.loc, std::move(val));
}

// arg_list_opt = (assign_expr ("," assign_expr)*)? ")"
std::vector<NonNullUniquePtr<ExprNode>> Parser::ArgListOpt_() {
  auto args = std::vector<NonNullUniquePtr<ExprNode>>{};
  if (Match_(")")) {
    return args;
  }
  do {
    args.push_back(AssignExpr_());
  } while (Match_(","));
  Expect_(")");
  return args;
}

[[noreturn]] void Parser::ErrorToken_(const Token& tok,
                                      std::string_view msg) const {
  ErrorAt(lexer_.filename(), lexer_.content(), tok.loc, "{}", msg);
}

[[noreturn]] void Parser::ErrorAt_(const Location& loc,
                                   std::string_view msg) const {
  ErrorAt(lexer_.filename(), lexer_.content(), loc, "{}", msg);
}
