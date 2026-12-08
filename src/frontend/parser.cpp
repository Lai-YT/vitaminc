#include "frontend/parser.hpp"

#include <fmt/core.h>

#include <cassert>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "ast/ast.hpp"
#include "error.hpp"
#include "frontend/lexer.hpp"
#include "support/location.hpp"
#include "support/operator.hpp"
#include "support/type.hpp"

namespace {

/// @brief Resolves `unknown_type` with `resolved_type`, forming a new type with
/// `resolved_type` as the inner type and `unknown_type` as the outer type,
/// wrapping `resolved_type`.
std::unique_ptr<Type> ResolveType(std::unique_ptr<Type> resolved_type,
                                  std::unique_ptr<Type> unknown_type) {
  if (unknown_type->IsPrim()) {
    assert(unknown_type->IsEqual(PrimitiveType::kUnknown));
    return resolved_type;
  }
  if (unknown_type->IsPtr()) {
    const auto& ptr_type = dynamic_cast<const PtrType&>(*unknown_type);
    resolved_type =
        ResolveType(std::move(resolved_type), ptr_type.base_type().Clone());
    return std::make_unique<PtrType>(std::move(resolved_type));
  }
  if (unknown_type->IsArr()) {
    const auto& arr_type = dynamic_cast<const ArrType&>(*unknown_type);
    resolved_type =
        ResolveType(std::move(resolved_type), arr_type.element_type().Clone());
    return std::make_unique<ArrType>(std::move(resolved_type), arr_type.len());
  }
  if (unknown_type->IsFunc()) {
    const auto& func_type = dynamic_cast<const FuncType&>(*unknown_type);
    resolved_type =
        ResolveType(std::move(resolved_type), func_type.return_type().Clone());
    auto param_types = std::vector<std::unique_ptr<Type>>{};
    for (const auto& param : func_type.param_types()) {
      param_types.push_back(param->Clone());
    }
    return std::make_unique<FuncType>(std::move(resolved_type),
                                      std::move(param_types),
                                      func_type.IsVariadic());
  }
  assert(false);
  return nullptr;
}

std::vector<std::unique_ptr<Type>> CloneParamTypes(
    const std::vector<std::unique_ptr<ParamNode>>& params) {
  auto param_types = std::vector<std::unique_ptr<Type>>{};
  param_types.reserve(params.size());
  for (const auto& param : params) {
    param_types.push_back(param->type->Clone());
  }
  return param_types;
}

bool IsTypeSpecifierStart(const Token& tok) {
  return tok.kind == TokenKind::kKeyword &&
         (tok.lex == "int" || tok.lex == "struct" || tok.lex == "union" ||
          tok.lex == "enum");
}

bool IsAbstractDeclaratorStart(const Token& tok) {
  return tok.lex == "*" || tok.lex == "(" || tok.lex == "[";
}

}  // namespace

std::unique_ptr<TransUnitNode> Parser::Parse() {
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
std::unique_ptr<TransUnitNode> Parser::TranslationUnit_() {
  const auto tu_loc =
      Peek_().kind != TokenKind::kEOF ? Peek_().loc : Location{};
  auto extern_decls = std::vector<std::unique_ptr<ExternDeclNode>>{};
  while (Peek_().kind != TokenKind::kEOF) {
    extern_decls.push_back(ExternalDecl_());
  }
  return std::make_unique<TransUnitNode>(tu_loc, std::move(extern_decls));
}

// external_decl =
//    declaration_specifiers
//    (";" |
//     declarator ("{" compound_stmt |
//                 init_declarator_initializer ("," init_declarator)* ";"))
std::unique_ptr<ExternDeclNode> Parser::ExternalDecl_() {
  const auto start_loc = Peek_().loc;
  auto decl_specifiers = DeclarationSpecifiers_();

  if (Match_(";")) {
    return std::make_unique<ExternDeclNode>(
        start_loc, BuildDeclStmt_(start_loc, std::move(decl_specifiers), {}));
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
    auto base_type = std::unique_ptr<Type>{};
    if (std::holds_alternative<std::unique_ptr<Type>>(decl_specifiers)) {
      base_type = std::move(std::get<std::unique_ptr<Type>>(decl_specifiers));
    } else {
      base_type =
          std::get<std::unique_ptr<DeclNode>>(decl_specifiers)->type->Clone();
    }
    const auto& func_type = dynamic_cast<const FuncType&>(*func_decl->type);
    auto resolved_return_type =
        ResolveType(std::move(base_type), func_type.return_type().Clone());
    auto param_types = std::vector<std::unique_ptr<Type>>{};
    for (const auto& param : func_type.param_types()) {
      param_types.push_back(param->Clone());
    }
    auto resolved_type = std::make_unique<FuncType>(
        std::move(resolved_return_type), std::move(param_types),
        func_type.IsVariadic());
    auto func_def = std::make_unique<FuncDefNode>(
        func_decl->loc, std::move(func_decl->id),
        std::move(func_decl->parameters), std::move(body),
        std::move(resolved_type));
    return std::make_unique<ExternDeclNode>(start_loc, std::move(func_def));
  }
  // Is a declaration.
  auto init_decl_list = std::vector<InitDeclarator>{};
  init_decl_list.push_back({std::move(decl), InitDeclaratorInitializer_()});
  while (Match_(",")) {
    init_decl_list.push_back(InitDeclarator_());
  }
  Expect_(";");

  return std::make_unique<ExternDeclNode>(
      start_loc, BuildDeclStmt_(start_loc, std::move(decl_specifiers),
                                std::move(init_decl_list)));
}

// decl = declaration_specifiers init_declarator_list_opt ";"
std::unique_ptr<DeclStmtNode> Parser::Declaration_() {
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

std::unique_ptr<DeclStmtNode> Parser::BuildDeclStmt_(
    Location loc, DeclSpecResult decl_specifiers,
    std::vector<InitDeclarator> init_decl_list) {
  // A single declaration may declare multiple identifiers.
  auto decl_list = std::vector<std::unique_ptr<DeclNode>>{};
  if (std::holds_alternative<std::unique_ptr<Type>>(decl_specifiers)) {
    auto type = std::move(std::get<std::unique_ptr<Type>>(decl_specifiers));
    if (init_decl_list.empty()) {
      // A stand-alone type that doesn't declare any identifier, e.g., `int;`.
      decl_list.push_back(
          std::make_unique<VarDeclNode>(loc, "", type->Clone()));
    }
    for (auto& init_declarator : init_decl_list) {
      auto& init_decl = init_declarator.decl;
      if (init_decl) {
        init_decl->type =
            ResolveType(type->Clone(), std::move(init_decl->type));
      } else {  // unnamed primitive type
        init_decl = std::make_unique<VarDeclNode>(loc, "", type->Clone());
      }
      PromoteRecordVarDecl_(init_declarator);
      ApplyInitializer_(init_declarator);
      decl_list.push_back(std::move(init_decl));
    }
  } else {
    // A struct, union, or enum specifier was parsed.
    auto decl = std::move(std::get<std::unique_ptr<DeclNode>>(decl_specifiers));
    const bool is_enum = !!dynamic_cast<const EnumDeclNode*>(decl.get());

    for (auto& init_declarator : init_decl_list) {
      auto& init_decl = init_declarator.decl;
      if (init_decl) {
        init_decl->type =
            ResolveType(decl->type->Clone(), std::move(init_decl->type));
      }
      PromoteRecordVarDecl_(init_declarator);
      ApplyInitializer_(init_declarator);
      decl_list.push_back(std::move(init_decl));
    }

    const auto* record_decl = dynamic_cast<const RecordDeclNode*>(decl.get());
    const bool is_forward_decl =
        record_decl && !record_decl->is_definition && init_decl_list.empty();
    // Emit type definitions and stand-alone forward declarations (`struct S;`),
    // but not tag references in variable declarations (`struct S x;`).
    if (is_enum || (record_decl && record_decl->is_definition) ||
        is_forward_decl) {
      // Insert the type declaration before any variable declarations.
      decl_list.insert(decl_list.begin(), std::move(decl));
    }
  }
  return std::make_unique<DeclStmtNode>(loc, std::move(decl_list));
}

// declaration_specifiers = type_specifier
/* TODO: storage class specifier, type qualifier, function specifier */
Parser::DeclSpecResult Parser::DeclarationSpecifiers_() {
  return TypeSpecifier_();
}

// type_specifier = "int" | struct_or_union_specifier | enum_specifier
Parser::DeclSpecResult Parser::TypeSpecifier_() {
  if (Match_("int")) {
    return std::make_unique<PrimType>(PrimitiveType::kInt);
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
std::unique_ptr<RecordDeclNode> Parser::StructOrUnionSpecifier_() {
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

  auto field_list = std::vector<std::unique_ptr<FieldNode>>{};
  auto fields = std::vector<std::unique_ptr<Field>>{};
  const bool is_definition = Match_("{");
  if (is_definition) {
    field_list = StructDeclarationList_();
    for (const auto& field : field_list) {
      fields.push_back(
          std::make_unique<Field>(field->id, field->type->Clone()));
    }
  } else if (type_id.empty()) {
    ErrorToken_(Peek_(), "expected identifier or '{'");
  }

  std::unique_ptr<Type> type =
      is_struct ? std::unique_ptr<Type>{std::make_unique<StructType>(
                      type_id, std::move(fields))}
                : std::unique_ptr<Type>{
                      std::make_unique<UnionType>(type_id, std::move(fields))};
  return std::make_unique<RecordDeclNode>(loc, std::move(type_id),
                                          std::move(type),
                                          std::move(field_list), is_definition);
}

// struct_declaration_list = struct_declaration+ "}"
std::vector<std::unique_ptr<FieldNode>> Parser::StructDeclarationList_() {
  auto fields = std::vector<std::unique_ptr<FieldNode>>{};
  do {
    auto decl_fields = StructDeclaration_();
    for (auto& field : decl_fields) {
      fields.push_back(std::move(field));
    }
  } while (!Check_("}") && Peek_().kind != TokenKind::kEOF);
  Expect_("}");
  return fields;
}

// struct_declaration = specifier_qualifier_list struct_declarator_list ";"
std::vector<std::unique_ptr<FieldNode>> Parser::StructDeclaration_() {
  auto type = SpecifierQualifierList_();
  auto fields = std::vector<std::unique_ptr<FieldNode>>{};
  do {
    auto decl = Declarator_();
    auto resolved_type = ResolveType(type->Clone(), std::move(decl->type));
    fields.push_back(std::make_unique<FieldNode>(decl->loc, std::move(decl->id),
                                                 std::move(resolved_type)));
  } while (Match_(","));
  Expect_(";");
  return fields;
}

// specifier_qualifier_list = type_specifier
std::unique_ptr<Type> Parser::SpecifierQualifierList_() {
  auto spec = TypeSpecifier_();
  if (std::holds_alternative<std::unique_ptr<Type>>(spec)) {
    return std::move(std::get<std::unique_ptr<Type>>(spec));
  }
  return std::get<std::unique_ptr<DeclNode>>(spec)->type->Clone();
}

// enum_specifier =
//    "enum" (id ("{" enumerator_list)? | "{" enumerator_list)
Parser::DeclSpecResult Parser::EnumSpecifier_() {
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
    auto enum_list = EnumeratorList_();
    auto enums = std::vector<std::unique_ptr<OptEnumConst>>{};
    for (const auto& enum_const : enum_list) {
      enums.push_back(std::make_unique<OptEnumConst>(
          enum_const->id, enum_const->int_const
                              ? std::optional{enum_const->int_const->val}
                              : std::nullopt));
    }
    auto type = std::make_unique<EnumType>(type_id, std::move(enums));
    return std::make_unique<EnumDeclNode>(
        loc, std::move(type_id), std::move(type), std::move(enum_list));
  }

  if (type_id.empty()) {
    ErrorToken_(Peek_(), "expected identifier or '{'");
  }
  return std::make_unique<EnumType>(
      std::move(type_id), std::vector<std::unique_ptr<OptEnumConst>>{});
}

// enumerator_list = enumerator ("," enumerator)* ","? "}"
std::vector<std::unique_ptr<EnumConstDeclNode>> Parser::EnumeratorList_() {
  auto enum_list = std::vector<std::unique_ptr<EnumConstDeclNode>>{};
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
std::unique_ptr<EnumConstDeclNode> Parser::Enumerator_() {
  const Token id = ExpectId_();
  auto enum_const = std::make_unique<EnumConstDeclNode>(id.loc, id.lex);
  if (Match_("=")) {
    auto expr = ConstExpr_();
    enum_const->int_const = std::unique_ptr<IntConstExprNode>(
        dynamic_cast<IntConstExprNode*>(expr.release()));
  }
  return enum_const;
}

// init_declarator = declarator init_declarator_initializer
Parser::InitDeclarator Parser::InitDeclarator_() {
  auto decl = Declarator_();
  return {std::move(decl), InitDeclaratorInitializer_()};
}

// init_declarator_initializer = ("=" initializer)?
std::optional<Parser::InitResult> Parser::InitDeclaratorInitializer_() {
  if (!Match_("=")) {
    return std::nullopt;
  }
  return Initializer_();
}

void Parser::PromoteRecordVarDecl_(InitDeclarator& init_declarator) {
  auto* var_decl = dynamic_cast<VarDeclNode*>(init_declarator.decl.get());
  if (!var_decl ||
      (!var_decl->type->IsStruct() && !var_decl->type->IsUnion())) {
    return;
  }

  init_declarator.decl = std::make_unique<RecordVarDeclNode>(
      var_decl->loc, std::move(var_decl->id), std::move(var_decl->type),
      std::vector<std::unique_ptr<InitExprNode>>{});
}

void Parser::ApplyInitializer_(InitDeclarator& init_declarator) {
  if (!init_declarator.initializer) {
    return;
  }

  auto& decl = init_declarator.decl;
  auto& initializer = *init_declarator.initializer;

  // Is a single initializer, e.g., 1.
  if (std::holds_alternative<std::unique_ptr<InitExprNode>>(initializer)) {
    auto init_expr =
        std::move(std::get<std::unique_ptr<InitExprNode>>(initializer));
    if (auto* var_decl = dynamic_cast<VarDeclNode*>(decl.get())) {
      var_decl->init = std::move(init_expr->expr);
    } else if (auto* record_decl =
                   dynamic_cast<RecordVarDeclNode*>(decl.get())) {
      record_decl->inits = std::move(init_expr->expr);
    } else if (dynamic_cast<ArrDeclNode*>(decl.get())) {
      ErrorAt_(init_expr->loc, "array initializer must be an initializer list");
    } else {
      ErrorAt_(init_expr->loc, "invalid initializer");
    }
    // Is moved.
    init_declarator.initializer.reset();
    return;
  }

  // Is an initializer list, e.g., {1, 2} or {1}.
  auto init_expr_list = std::move(
      std::get<std::vector<std::unique_ptr<InitExprNode>>>(initializer));
  if (auto* arr_decl = dynamic_cast<ArrDeclNode*>(decl.get())) {
    arr_decl->init_list = std::move(init_expr_list);
  } else if (auto* record_decl = dynamic_cast<RecordVarDeclNode*>(decl.get())) {
    record_decl->inits = std::move(init_expr_list);
  } else if (auto* var_decl = dynamic_cast<VarDeclNode*>(decl.get())) {
    if (init_expr_list.size() == 1) {
      var_decl->init = std::move(init_expr_list.front());
    } else {
      ErrorAt_(init_expr_list.at(1)->loc,
               "excess elements in scalar initializer");
    }
  } else {
    ErrorAt_(init_expr_list.front()->loc, "invalid initializer");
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
std::unique_ptr<DeclNode> Parser::Declarator_() {
  const int ptr_count = PointerOpt_();
  auto decl = DirectDeclarator_();
  for (int i = 0; i < ptr_count; ++i) {
    auto unknown_ptr_type = std::make_unique<PtrType>(
        std::make_unique<PrimType>(PrimitiveType::kUnknown));
    decl->type =
        ResolveType(std::move(unknown_ptr_type), std::move(decl->type));
  }
  return decl;
}

// direct_declarator =
//    (id | "(" declarator ")") ("[" num "]" | "(" parameter_type_list_opt)*
/* TODO: identifier list */
/* The identifier may be a type name. */
/* TODO: direct declarator ( identifier list ) */
std::unique_ptr<DeclNode> Parser::DirectDeclarator_() {
  std::unique_ptr<DeclNode> decl;
  if (Match_("(")) {
    decl = Declarator_();
    Expect_(")");
  } else {
    const Token id = ExpectId_();
    auto type = std::make_unique<PrimType>(PrimitiveType::kUnknown);
    decl = std::make_unique<VarDeclNode>(id.loc, id.lex, std::move(type));
  }

  while (Check_("[") || Check_("(")) {
    if (Match_("[")) {
      const Token num = ExpectNum_();
      Expect_("]");
      auto type = std::make_unique<ArrType>(std::move(decl->type), num.num);
      if (!dynamic_cast<ArrDeclNode*>(decl.get())) {
        decl = std::make_unique<ArrDeclNode>(
            decl->loc, decl->id, std::move(type),
            std::vector<std::unique_ptr<InitExprNode>>{});
      } else {
        decl->type = std::move(type);
      }
    } else if (Match_("(")) {
      auto param_list = ParameterTypeListOpt_();
      auto param_types = CloneParamTypes(param_list.params);
      auto return_type = std::make_unique<PrimType>(PrimitiveType::kUnknown);
      auto func_type = std::make_unique<FuncType>(std::move(return_type),
                                                  std::move(param_types),
                                                  param_list.is_variadic);
      // If the direct declarator has a pointer type, this is a declaration of a
      // function pointer, not a function.
      if (decl->type->IsPtr()) {
        decl->type = ResolveType(std::move(func_type), std::move(decl->type));
      } else {
        decl = std::make_unique<FuncDeclNode>(decl->loc, std::move(decl->id),
                                              std::move(param_list.params),
                                              std::move(func_type));
      }
    }
  }
  return decl;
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
  return list;
}

// parameter_declaration =
//    declaration_specifiers (declarator | abstract_declarator_opt)
std::unique_ptr<ParamNode> Parser::ParameterDeclaration_() {
  const auto spec_loc = Peek_().loc;
  auto decl_spec = DeclarationSpecifiers_();
  auto base_type = std::unique_ptr<Type>{};
  if (std::holds_alternative<std::unique_ptr<Type>>(decl_spec)) {
    base_type = std::move(std::get<std::unique_ptr<Type>>(decl_spec));
  } else {
    base_type = std::get<std::unique_ptr<DeclNode>>(decl_spec)->type->Clone();
  }

  // Determine whether this parameter has a named declarator or an abstract
  // declarator (or none).
  if (Check_(",") || Check_(")")) {
    return std::make_unique<ParamNode>(spec_loc, "", std::move(base_type));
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
      if (next.lex == ")" || next.lex == "..." || IsTypeSpecifierStart(next)) {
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
    return std::make_unique<ParamNode>(decl->loc, std::move(decl->id),
                                       std::move(resolved_type));
  }

  auto abs_type = AbstractDeclaratorOpt_();
  return std::make_unique<ParamNode>(
      spec_loc, "", ResolveType(std::move(base_type), std::move(abs_type)));
}

// type_name = specifier_qualifier_list abstract_declarator_opt
std::unique_ptr<Type> Parser::TypeName_() {
  auto spec_type = SpecifierQualifierList_();
  auto abs_type = AbstractDeclaratorOpt_();
  return ResolveType(std::move(spec_type), std::move(abs_type));
}

// abstract_declarator_opt = abstract_declarator?
std::unique_ptr<Type> Parser::AbstractDeclaratorOpt_() {
  if (IsAbstractDeclaratorStart(Peek_())) {
    return AbstractDeclarator_();
  }
  return std::make_unique<PrimType>(PrimitiveType::kUnknown);
}

// abstract_declarator = "*"* direct_abstract_declarator | "*"+
std::unique_ptr<Type> Parser::AbstractDeclarator_() {
  const int ptr_count = PointerOpt_();
  auto type = (Check_("(") || Check_("["))
                  ? DirectAbstractDeclarator_()
                  : std::make_unique<PrimType>(PrimitiveType::kUnknown);
  for (int i = 0; i < ptr_count; ++i) {
    type = std::make_unique<PtrType>(std::move(type));
  }
  return type;
}

// direct_abstract_declarator = ("(" abstract_declarator ")")? ("[" num "]" |
//    "(" parameter_type_list_opt)*
std::unique_ptr<Type> Parser::DirectAbstractDeclarator_() {
  std::unique_ptr<Type> type =
      std::make_unique<PrimType>(PrimitiveType::kUnknown);

  if (Check_("(") && IsAbstractDeclaratorStart(Peek_(1))) {
    Consume_();  // "("
    type = AbstractDeclarator_();
    Expect_(")");
  }

  while (Check_("[") || Check_("(")) {
    if (Match_("[")) {
      const Token num = ExpectNum_();
      Expect_("]");
      type = std::make_unique<ArrType>(std::move(type), num.num);
    } else if (Match_("(")) {
      auto param_list = ParameterTypeListOpt_();
      auto param_types = CloneParamTypes(param_list.params);
      auto func_type = std::make_unique<FuncType>(
          std::make_unique<PrimType>(PrimitiveType::kUnknown),
          std::move(param_types), param_list.is_variadic);
      type = ResolveType(std::move(func_type), std::move(type));
    }
  }
  return type;
}

// initializer = "{" initializer_list | assign_expr
Parser::InitResult Parser::Initializer_() {
  if (Match_("{")) {
    return InitializerList_();
  }
  const auto loc = Peek_().loc;
  auto expr = AssignExpr_();
  return std::make_unique<InitExprNode>(
      loc, std::vector<std::unique_ptr<DesNode>>{}, std::move(expr));
}

// initializer_list =
//    designation_opt assign_expr ("," designation_opt assign_expr)* ","? "}"
std::vector<std::unique_ptr<InitExprNode>> Parser::InitializerList_() {
  auto list = std::vector<std::unique_ptr<InitExprNode>>{};
  while (true) {
    auto des = DesignationOpt_();
    auto expr = AssignExpr_();
    const auto& loc = expr->loc;
    list.push_back(
        std::make_unique<InitExprNode>(loc, std::move(des), std::move(expr)));
    if (!Match_(",") || Check_("}")) {
      break;
    }
  }
  Expect_("}");
  return list;
}

// designation_opt = (designator+ "=")?
std::vector<std::unique_ptr<DesNode>> Parser::DesignationOpt_() {
  auto des_list = std::vector<std::unique_ptr<DesNode>>{};
  if (!Check_("[") && !Check_(".")) {
    return des_list;
  }
  while (Check_("[") || Check_(".")) {
    des_list.push_back(Designator_());
  }
  Expect_("=");
  return des_list;
}

// designator = "[" const_expr "]" | "." id
std::unique_ptr<DesNode> Parser::Designator_() {
  if (Match_("[")) {
    auto idx = ConstExpr_();
    const auto loc = idx->loc;
    Expect_("]");
    return std::make_unique<ArrDesNode>(loc, std::move(idx));
  }
  Expect_(".");
  const Token id = ExpectId_();
  return std::make_unique<IdDesNode>(id.loc, id.lex);
}

// compound_stmt = (decl | stmt)* "}"
std::unique_ptr<CompoundStmtNode> Parser::CompoundStmt_(Location loc) {
  auto stmts = std::vector<std::unique_ptr<StmtNode>>{};
  while (!Check_("}") && Peek_().kind != TokenKind::kEOF) {
    if (IsTypeSpecifierStart(Peek_())) {
      stmts.push_back(Declaration_());
    } else {
      stmts.push_back(Stmt_());
    }
  }
  Expect_("}");
  return std::make_unique<CompoundStmtNode>(loc, std::move(stmts));
}

// stmt = "{" compound_stmt
//      | "if" "(" expr ")" stmt ("else" stmt)?
//      | "switch" "(" expr ")" stmt
//      | "while" "(" expr ")" stmt
//      | "do" stmt "while" "(" expr ")" ";"
//      | "for" "(" loop_init expr_opt ";" expr_opt ")" stmt
//      | "return" expr ";"
//      | "break" ";"
//      | "continue" ";"
//      | "goto" id ";"
//      | "case" const_expr ":" stmt
//      | "default" ":" stmt
//      | id ":" stmt
//      | expr_opt ";"
std::unique_ptr<StmtNode> Parser::Stmt_() {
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
    auto else_stmt = std::unique_ptr<StmtNode>{};
    if (Match_("else")) {
      else_stmt = Stmt_();
    }
    return std::make_unique<IfStmtNode>(
        kw.loc, std::move(pred), std::move(then_stmt), std::move(else_stmt));
  }
  if (Check_("switch")) {
    const Token kw = Consume_();
    Expect_("(");
    auto ctrl = Expr_();
    Expect_(")");
    auto body = Stmt_();
    return std::make_unique<SwitchStmtNode>(kw.loc, std::move(ctrl),
                                            std::move(body));
  }
  if (Check_("while")) {
    const Token kw = Consume_();
    Expect_("(");
    auto pred = Expr_();
    Expect_(")");
    auto body = Stmt_();
    return std::make_unique<WhileStmtNode>(kw.loc, std::move(pred),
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
    return std::make_unique<WhileStmtNode>(kw.loc, std::move(pred),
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
    return std::make_unique<ForStmtNode>(kw.loc, std::move(init),
                                         std::move(cond), std::move(step),
                                         std::move(body));
  }
  if (Check_("return")) {
    const Token kw = Consume_();
    auto expr = Expr_();
    Expect_(";");
    return std::make_unique<ReturnStmtNode>(kw.loc, std::move(expr));
  }
  if (Check_("break")) {
    const Token kw = Consume_();
    Expect_(";");
    return std::make_unique<BreakStmtNode>(kw.loc);
  }
  if (Check_("continue")) {
    const Token kw = Consume_();
    Expect_(";");
    return std::make_unique<ContinueStmtNode>(kw.loc);
  }
  if (Check_("goto")) {
    const Token kw = Consume_();
    const Token id = ExpectId_();
    Expect_(";");
    return std::make_unique<GotoStmtNode>(kw.loc, id.lex);
  }
  if (Check_("case")) {
    const Token kw = Consume_();
    auto expr = ConstExpr_();
    Expect_(":");
    auto stmt = Stmt_();
    return std::make_unique<CaseStmtNode>(kw.loc, std::move(expr),
                                          std::move(stmt));
  }
  if (Check_("default")) {
    const Token kw = Consume_();
    Expect_(":");
    auto stmt = Stmt_();
    return std::make_unique<DefaultStmtNode>(kw.loc, std::move(stmt));
  }
  if (Peek_(0).kind == TokenKind::kIdentifier && Peek_(1).lex == ":") {
    const Token id = Consume_();
    Consume_();  // ":"
    auto stmt = Stmt_();
    return std::make_unique<IdLabeledStmtNode>(id.loc, id.lex, std::move(stmt));
  }

  const auto loc = Peek_().loc;
  auto expr = ExprOpt_();
  Expect_(";");
  return std::make_unique<ExprStmtNode>(loc, std::move(expr));
}

// loop_init = decl | expr_opt ";"
std::unique_ptr<LoopInitNode> Parser::LoopInit_() {
  if (IsTypeSpecifierStart(Peek_())) {
    auto decl = Declaration_();
    const auto loc = decl->loc;
    return std::make_unique<LoopInitNode>(loc, std::move(decl));
  }
  const auto loc = Peek_().loc;
  auto expr = ExprOpt_();
  Expect_(";");
  return std::make_unique<LoopInitNode>(loc, std::move(expr));
}

// expr_opt = expr?
std::unique_ptr<ExprNode> Parser::ExprOpt_() {
  if (Check_(";") || Check_(")")) {
    return std::make_unique<NullExprNode>(Peek_().loc);
  }
  return Expr_();
}

template <typename NextFn, typename MatchFn>
std::unique_ptr<ExprNode> Parser::ParseLeftAssocBinary_(NextFn next,
                                                        MatchFn match) {
  auto lhs = (this->*next)();
  while (auto op = match(Peek_().lex)) {
    const Token op_tok = Consume_();
    auto rhs = (this->*next)();
    lhs = std::make_unique<BinaryExprNode>(op_tok.loc, *op, std::move(lhs),
                                           std::move(rhs));
  }
  return lhs;
}

// expr = assign_expr ("," assign_expr)*
std::unique_ptr<ExprNode> Parser::Expr_() {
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
std::unique_ptr<ExprNode> Parser::AssignExpr_() {
  auto lhs = CondExpr_();
  if (Check_("=")) {
    const Token op_tok = Consume_();
    auto rhs = AssignExpr_();
    return std::make_unique<SimpleAssignmentExprNode>(
        op_tok.loc, std::move(lhs), std::move(rhs));
  }
  return lhs;
}

// cond_expr = logic_or_expr ("?" expr ":" cond_expr)?
std::unique_ptr<ExprNode> Parser::CondExpr_() {
  auto cond = LogicOrExpr_();
  if (Check_("?")) {
    const Token q_tok = Consume_();
    auto then_expr = Expr_();
    Expect_(":");
    auto else_expr = CondExpr_();
    return std::make_unique<CondExprNode>(
        q_tok.loc, std::move(cond), std::move(then_expr), std::move(else_expr));
  }
  return cond;
}

// const_expr = cond_expr
std::unique_ptr<ExprNode> Parser::ConstExpr_() {
  return CondExpr_();
}

// logic_or_expr = logic_and_expr ("||" logic_and_expr)*
std::unique_ptr<ExprNode> Parser::LogicOrExpr_() {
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
std::unique_ptr<ExprNode> Parser::LogicAndExpr_() {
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
std::unique_ptr<ExprNode> Parser::InclusiveOrExpr_() {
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
std::unique_ptr<ExprNode> Parser::ExclusiveOrExpr_() {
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
std::unique_ptr<ExprNode> Parser::AndExpr_() {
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
std::unique_ptr<ExprNode> Parser::EqExpr_() {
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
std::unique_ptr<ExprNode> Parser::RelationalExpr_() {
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
std::unique_ptr<ExprNode> Parser::ShiftExpr_() {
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
std::unique_ptr<ExprNode> Parser::AddExpr_() {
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
std::unique_ptr<ExprNode> Parser::MulExpr_() {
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

// cast_expr = unary_expr
std::unique_ptr<ExprNode> Parser::CastExpr_() {
  return UnaryExpr_();
}

// unary_expr = ("++" | "--" | "+" | "-" | "!" | "&" | "*" | "~") unary_expr
//            | "sizeof" "(" type_name ")"
//            | "sizeof" unary_expr
//            | postfix_expr
std::unique_ptr<ExprNode> Parser::UnaryExpr_() {
  auto match_unary = [](std::string_view lex) -> std::optional<UnaryOperator> {
    if (lex == "++") {
      return UnaryOperator::kIncr;
    }
    if (lex == "--") {
      return UnaryOperator::kDecr;
    }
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

  if (auto op = match_unary(Peek_().lex)) {
    const Token op_tok = Consume_();
    return std::make_unique<UnaryExprNode>(op_tok.loc, *op, UnaryExpr_());
  }

  if (Check_("sizeof")) {
    const Token kw = Consume_();
    if (Check_("(") && IsTypeSpecifierStart(Peek_(1))) {
      Consume_();  // "("
      auto type = TypeName_();
      Expect_(")");
      return std::make_unique<UnaryExprNode>(kw.loc, UnaryOperator::kSizeof,
                                             std::move(type));
    }
    return std::make_unique<UnaryExprNode>(kw.loc, UnaryOperator::kSizeof,
                                           UnaryExpr_());
  }

  return PostfixExpr_();
}

// postfix_expr =
//    primary_expr ("(" arg_list_opt | "[" expr "]" | "++" | "--" | "." id |
//    "->" id)*
std::unique_ptr<ExprNode> Parser::PostfixExpr_() {
  const auto start_loc = Peek_().loc;
  auto expr = PrimaryExpr_();
  while (true) {
    if (Match_("(")) {
      auto args = ArgListOpt_();
      expr = std::make_unique<FuncCallExprNode>(start_loc, std::move(expr),
                                                std::move(args));
    } else if (Match_("[")) {
      auto idx = Expr_();
      Expect_("]");
      expr = std::make_unique<ArrSubExprNode>(start_loc, std::move(expr),
                                              std::move(idx));
    } else if (Match_("++")) {
      expr = std::make_unique<PostfixArithExprNode>(
          start_loc, PostfixOperator::kIncr, std::move(expr));
    } else if (Match_("--")) {
      expr = std::make_unique<PostfixArithExprNode>(
          start_loc, PostfixOperator::kDecr, std::move(expr));
    } else if (Match_(".")) {
      const Token id = ExpectId_();
      expr = std::make_unique<RecordMemExprNode>(
          start_loc, PostfixOperator::kDot, std::move(expr), id.lex);
    } else if (Match_("->")) {
      const Token id = ExpectId_();
      expr = std::make_unique<RecordMemExprNode>(
          start_loc, PostfixOperator::kArrow, std::move(expr), id.lex);
    } else {
      break;
    }
  }
  return expr;
}

// primary_expr = id | num | "(" expr ")"
std::unique_ptr<ExprNode> Parser::PrimaryExpr_() {
  const auto& tok = Peek_();
  if (tok.kind == TokenKind::kIdentifier) {
    return Id_();
  }
  if (tok.kind == TokenKind::kNumber) {
    return Constant_();
  }
  if (Match_("(")) {
    auto expr = Expr_();
    Expect_(")");
    return expr;
  }
  ErrorToken_(tok, "expected an identifier, a number, or '('");
}

std::unique_ptr<IdExprNode> Parser::Id_() {
  const Token id = ExpectId_();
  return std::make_unique<IdExprNode>(id.loc, id.lex);
}

std::unique_ptr<ExprNode> Parser::Constant_() {
  const Token num = ExpectNum_();
  return std::make_unique<IntConstExprNode>(num.loc, num.num);
}

// arg_list_opt = (assign_expr ("," assign_expr)*)? ")"
std::vector<std::unique_ptr<ArgExprNode>> Parser::ArgListOpt_() {
  auto args = std::vector<std::unique_ptr<ArgExprNode>>{};
  if (Match_(")")) {
    return args;
  }
  do {
    auto arg_expr = AssignExpr_();
    const auto loc = arg_expr->loc;
    args.push_back(std::make_unique<ArgExprNode>(loc, std::move(arg_expr)));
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
