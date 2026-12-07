#ifndef PARSER_HPP_
#define PARSER_HPP_

#include <cstddef>
#include <deque>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "ast/ast.hpp"
#include "frontend/lexer.hpp"
#include "support/location.hpp"
#include "support/type.hpp"

class Parser {
 public:
  explicit Parser(Lexer& lexer) : lexer_{lexer} {}

  std::unique_ptr<TransUnitNode> Parse();

 private:
  struct ParameterList {
    std::vector<std::unique_ptr<ParamNode>> params;
    bool is_variadic = false;
  };

  using DeclSpecResult =
      std::variant<std::unique_ptr<Type>, std::unique_ptr<DeclNode>>;
  using InitResult = std::variant<std::unique_ptr<InitExprNode>,
                                  std::vector<std::unique_ptr<InitExprNode>>>;

  /// @brief Keeps a parsed initializer separate until the declarator type is
  /// resolved.
  struct InitDeclarator {
    std::unique_ptr<DeclNode> decl;
    std::optional<InitResult> initializer;
  };

  // NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members)
  Lexer& lexer_;

  /// @brief Lookahead token buffer.
  std::deque<Token> token_buffer_;

  /// @brief Tag names of struct, union, and enum types whose `DeclNode` has
  /// already been emitted in this translation unit, so subsequent references
  /// (e.g., `struct S x;`) do not emit duplicate type declarations.
  std::set<std::string> declared_tag_types_;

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
  std::unique_ptr<TransUnitNode> TranslationUnit_();
  std::unique_ptr<ExternDeclNode> ExternalDecl_();

  /* Declarations & Types */
  std::unique_ptr<DeclStmtNode> Declaration_();
  /// @brief Resolve declarator types against `decl_specifiers`, register any
  /// newly defined record/enum types, and build a `DeclStmtNode` (shared by
  /// `Declaration_` and `ExternalDecl_`).
  std::unique_ptr<DeclStmtNode> BuildDeclStmt_(
      Location loc, DeclSpecResult decl_specifiers,
      std::vector<InitDeclarator> init_decl_list);
  void PromoteRecordVarDecl_(InitDeclarator&);
  /// @brief Apply the initializer to the declaration. The declarator type
  /// should already be resolved.
  void ApplyInitializer_(InitDeclarator&);
  DeclSpecResult DeclarationSpecifiers_();
  DeclSpecResult TypeSpecifier_();
  std::unique_ptr<RecordDeclNode> StructOrUnionSpecifier_();
  std::vector<std::unique_ptr<FieldNode>> StructDeclarationList_();
  std::vector<std::unique_ptr<FieldNode>> StructDeclaration_();
  std::unique_ptr<Type> SpecifierQualifierList_();
  DeclSpecResult EnumSpecifier_();
  std::vector<std::unique_ptr<EnumConstDeclNode>> EnumeratorList_();
  std::unique_ptr<EnumConstDeclNode> Enumerator_();

  InitDeclarator InitDeclarator_();
  /// @brief Parse the optional `("=" initializer)?` tail.
  std::optional<InitResult> InitDeclaratorInitializer_();
  std::unique_ptr<DeclNode> Declarator_();
  std::unique_ptr<DeclNode> DirectDeclarator_();
  int PointerOpt_();

  ParameterList ParameterTypeListOpt_();
  ParameterList ParameterTypeList_();
  std::unique_ptr<ParamNode> ParameterDeclaration_();
  std::unique_ptr<Type> TypeName_();
  std::unique_ptr<Type> AbstractDeclaratorOpt_();
  std::unique_ptr<Type> AbstractDeclarator_();
  std::unique_ptr<Type> DirectAbstractDeclarator_();

  InitResult Initializer_();
  std::vector<std::unique_ptr<InitExprNode>> InitializerList_();
  std::vector<std::unique_ptr<DesNode>> DesignationOpt_();
  std::unique_ptr<DesNode> Designator_();

  /* Statements */
  std::unique_ptr<CompoundStmtNode> CompoundStmt_(Location loc);
  std::unique_ptr<StmtNode> Stmt_();
  std::unique_ptr<LoopInitNode> LoopInit_();

  /* Expressions */
  std::unique_ptr<ExprNode> ExprOpt_();
  std::unique_ptr<ExprNode> Expr_();
  std::unique_ptr<ExprNode> AssignExpr_();
  std::unique_ptr<ExprNode> CondExpr_();
  std::unique_ptr<ExprNode> ConstExpr_();
  std::unique_ptr<ExprNode> LogicOrExpr_();
  std::unique_ptr<ExprNode> LogicAndExpr_();
  std::unique_ptr<ExprNode> InclusiveOrExpr_();
  std::unique_ptr<ExprNode> ExclusiveOrExpr_();
  std::unique_ptr<ExprNode> AndExpr_();
  std::unique_ptr<ExprNode> EqExpr_();
  std::unique_ptr<ExprNode> RelationalExpr_();
  std::unique_ptr<ExprNode> ShiftExpr_();
  std::unique_ptr<ExprNode> AddExpr_();
  std::unique_ptr<ExprNode> MulExpr_();
  std::unique_ptr<ExprNode> CastExpr_();
  std::unique_ptr<ExprNode> UnaryExpr_();
  std::unique_ptr<ExprNode> PostfixExpr_();
  std::unique_ptr<ExprNode> PrimaryExpr_();
  std::unique_ptr<IdExprNode> Id_();
  std::unique_ptr<ExprNode> Constant_();
  std::vector<std::unique_ptr<ArgExprNode>> ArgListOpt_();

  template <typename NextFn, typename MatchFn>
  std::unique_ptr<ExprNode> ParseLeftAssocBinary_(NextFn next, MatchFn match);

  [[noreturn]] void ErrorToken_(const Token& tok, std::string_view msg) const;
  [[noreturn]] void ErrorAt_(const Location& loc, std::string_view msg) const;
};

#endif  // PARSER_HPP_
