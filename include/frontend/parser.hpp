#ifndef VITAMINC_INCLUDE_FRONTEND_PARSER_HPP_
#define VITAMINC_INCLUDE_FRONTEND_PARSER_HPP_

#include <cstddef>
#include <deque>
#include <string_view>
#include <variant>
#include <vector>

#include "ast/ast.hpp"
#include "frontend/lexer.hpp"
#include "frontend/location.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

class Parser {
 public:
  explicit Parser(Lexer& lexer) : lexer_{lexer} {}

  NonNullUniquePtr<TransUnitNode> Parse();

 private:
  struct ParameterList {
    std::vector<NonNullUniquePtr<ParamNode>> params;
    bool is_variadic = false;
  };

  using TypeSpec =
      std::variant<NonNullUniquePtr<Type>, NonNullUniquePtr<DeclNode>>;

  struct DeclSpec {
    TypeSpec type_spec;
    StorageClass storage_class;
  };

  /// @brief Keeps a parsed initializer separate until the declarator type is
  /// resolved.
  struct InitDeclarator {
    NonNullUniquePtr<DeclNode> decl;
    NullableUniquePtr<ExprNode> initializer;
  };

  // NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members)
  Lexer& lexer_;

  /// @brief Lookahead token buffer.
  std::deque<Token> token_buffer_;

  const Token& Peek_(std::size_t offset = 0);
  Token Consume_();

  /// @brief Check whether the next token's lexeme is `lex` without consuming.
  bool Check_(std::string_view lex);
  /// @brief Consume the token if its lexeme is `lex` and return `true`,
  /// otherwise return `false` without consuming.
  bool Match_(std::string_view lex);
  /// @brief Consume the token if its lexeme is `lex` and return the token,
  /// otherwise exit with error.
  Token Expect_(std::string_view lex);
  Token ExpectId_();
  Token ExpectNum_();

  /* Top-level */
  NonNullUniquePtr<TransUnitNode> TranslationUnit_();
  NonNullUniquePtr<ExternDeclNode> ExternalDecl_();

  /* Declarations & Types */
  NonNullUniquePtr<DeclStmtNode> Declaration_();
  /// @brief Resolve declarator types against `decl_specifiers` and build a
  /// `DeclStmtNode` (shared by `Declaration_` and `ExternalDecl_`).
  NonNullUniquePtr<DeclStmtNode> BuildDeclStmt_(
      Location loc, DeclSpec decl_specifiers,
      std::vector<InitDeclarator> init_decl_list);
  /// @brief Apply the initializer to the declaration. The declarator type
  /// should already be resolved.
  void ApplyInitializer_(InitDeclarator&) const;
  DeclSpec DeclarationSpecifiers_();
  TypeSpec TypeSpecifier_();
  NonNullUniquePtr<RecordDeclNode> StructOrUnionSpecifier_();
  std::vector<NonNullUniquePtr<FieldNode>> StructDeclarationList_();
  std::vector<NonNullUniquePtr<FieldNode>> StructDeclaration_();
  /// @return The type represented by the type specifier, whether specified
  /// directly or through a declaration.
  NonNullUniquePtr<Type> ExtractDeclaredType_(const TypeSpec&) const;
  NonNullUniquePtr<Type> SpecifierQualifierList_();
  TypeSpec EnumSpecifier_();
  std::vector<NonNullUniquePtr<EnumConstDeclNode>> EnumeratorList_();
  NonNullUniquePtr<EnumConstDeclNode> Enumerator_();

  InitDeclarator InitDeclarator_();
  /// @brief Parse the optional `("=" initializer)?` tail.
  /// @brief `nullptr` if no tail.
  NullableUniquePtr<ExprNode> InitDeclaratorInitializer_();
  NonNullUniquePtr<DeclNode> Declarator_();
  NonNullUniquePtr<DeclNode> DirectDeclarator_();
  NonNullUniquePtr<ArrType> ParseArrayType_();
  int PointerOpt_();

  ParameterList ParameterTypeListOpt_();
  ParameterList ParameterTypeList_();
  NonNullUniquePtr<ParamNode> ParameterDeclaration_();
  NonNullUniquePtr<Type> TypeName_();
  NonNullUniquePtr<Type> AbstractDeclaratorOpt_();
  NonNullUniquePtr<Type> AbstractDeclarator_();
  NonNullUniquePtr<Type> DirectAbstractDeclarator_();

  NonNullUniquePtr<ExprNode> Initializer_();
  NonNullUniquePtr<InitListExprNode> InitializerList_(Location lbrace);

  /* Statements */
  NonNullUniquePtr<CompoundStmtNode> CompoundStmt_(Location loc);
  NonNullUniquePtr<StmtNode> Stmt_();
  NonNullUniquePtr<LoopInitNode> LoopInit_();

  /* Expressions */
  NonNullUniquePtr<ExprNode> ExprOpt_();
  NonNullUniquePtr<ExprNode> Expr_();
  NonNullUniquePtr<ExprNode> AssignExpr_();
  NonNullUniquePtr<ExprNode> CondExpr_();
  NonNullUniquePtr<ExprNode> ConstExpr_();
  NonNullUniquePtr<ExprNode> LogicOrExpr_();
  NonNullUniquePtr<ExprNode> LogicAndExpr_();
  NonNullUniquePtr<ExprNode> InclusiveOrExpr_();
  NonNullUniquePtr<ExprNode> ExclusiveOrExpr_();
  NonNullUniquePtr<ExprNode> AndExpr_();
  NonNullUniquePtr<ExprNode> EqExpr_();
  NonNullUniquePtr<ExprNode> RelationalExpr_();
  NonNullUniquePtr<ExprNode> ShiftExpr_();
  NonNullUniquePtr<ExprNode> AddExpr_();
  NonNullUniquePtr<ExprNode> MulExpr_();
  NonNullUniquePtr<ExprNode> CastExpr_();
  NonNullUniquePtr<ExprNode> UnaryExpr_();
  NonNullUniquePtr<ExprNode> PostfixExpr_();
  NonNullUniquePtr<ExprNode> PrimaryExpr_();
  NonNullUniquePtr<IdExprNode> Id_();
  NonNullUniquePtr<ExprNode> Constant_();
  NonNullUniquePtr<ExprNode> StringLiteral_();
  std::vector<NonNullUniquePtr<ExprNode>> ArgListOpt_();

  template <typename NextFn, typename MatchFn>
  NonNullUniquePtr<ExprNode> ParseLeftAssocBinary_(NextFn next, MatchFn match);

  [[noreturn]] void ErrorToken_(const Token& tok, std::string_view msg) const;
  [[noreturn]] void ErrorAt_(const Location& loc, std::string_view msg) const;
};

#endif  // VITAMINC_INCLUDE_FRONTEND_PARSER_HPP_
