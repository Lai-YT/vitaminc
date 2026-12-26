#ifndef VITAMINC_INCLUDE_AST_AST_HPP_
#define VITAMINC_INCLUDE_AST_AST_HPP_

#include <cassert>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "ast/visitor.hpp"
#include "frontend/location.hpp"
#include "support/operator.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

/// @brief The most general base node of the Abstract Syntax Tree.
/// @note This is an abstract class.
struct AstNode {
  virtual void Accept(NonModifyingVisitor&) const;
  virtual void Accept(ModifyingVisitor&);

  /// @note To make the class abstract.
  virtual ~AstNode() = 0;

  AstNode(Location loc) : loc{loc} {}

  // Delete copy/move operations to avoid slicing. [1]
  // And "You almost never want to copy or move polymorphic objects. They
  // generally live on the heap, and are accessed via (smart) pointers." [2]
  // [1]
  // https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rc-copy-virtual
  // [2] https://stackoverflow.com/a/54792149

  AstNode(const AstNode&) = delete;
  AstNode& operator=(const AstNode&) = delete;
  AstNode(AstNode&&) = delete;
  AstNode& operator=(AstNode&&) = delete;

  Location loc;
};

// NOLINTBEGIN(cppcoreguidelines-special-member-functions):
// Since the base class `AstNode` doesn't have a pure virtual destructor,
// subclasses have to mark their destructors as pure virtual again to make the
// class abstract. The destructor is then defined out-of-class using `=
// default`; we do not actually define a custom destructor.

/// @note This is an abstract class.
struct StmtNode : public AstNode {
  using AstNode::AstNode;

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  /// @note To make the class abstract.
  ~StmtNode() override = 0;
};

// NOLINTEND(cppcoreguidelines-special-member-functions)

/// @brief The storage-class specifiers.
enum class StorageClass : std::uint8_t {
  kNone,
  kExtern,
  kStatic,
};

/// @brief Linkage of an identifier.
enum class Linkage : std::uint8_t {
  kNone,
  kInternal,
  kExternal,
};

/// @brief Storage duration of an object.
enum class StorageDuration : std::uint8_t {
  kAutomatic,
  kStatic,
};

/// @note This is an abstract class.
struct DeclNode  // NOLINT(cppcoreguidelines-special-member-functions)
    : public AstNode {
  DeclNode(Location loc, std::string id, NonNullUniquePtr<Type> type)
      : AstNode{loc}, id{std::move(id)}, type{std::move(type)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  /// @brief A declaration is unnamed if an id is absent (i.e., is empty).
  bool IsUnnamed() const noexcept {
    return id.empty();
  }

  /// @note To make the class abstract.
  ~DeclNode() override = 0;

  std::string id;
  NonNullUniquePtr<Type> type;
  StorageClass storage_class = StorageClass::kNone;
  Linkage linkage = Linkage::kNone;
};

enum class ValueCategory : std::uint8_t { kRvalue, kLvalue };

/// @note This is an abstract class.
struct ExprNode  // NOLINT(cppcoreguidelines-special-member-functions)
    : public AstNode {
  using AstNode::AstNode;

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  /// @note To make the class abstract.
  ~ExprNode() override = 0;

  NonNullUniquePtr<Type> type = MakeNonNullUniquePtr<UnknownType>();
  ValueCategory value_category = ValueCategory::kRvalue;

  bool IsLvalue() const {
    return value_category == ValueCategory::kLvalue;
  }

  // 6.3.2.1 A modifiable lvalue is an lvalue that does not have array type,
  // does not have an incomplete type, does not have a const-qualified type, and
  // if it is a structure or union, does not have any member (including,
  // recursively, any member or element of all contained aggregates or unions)
  // with a const-qualified type.
  bool IsModifiableLvalue() const noexcept {
    return IsLvalue() && !type->Is<ArrType>() && !type->IsIncomplete();
  }

  /// @brief The value if the expression is a integer constant expression.
  std::optional<std::int64_t> int_const_val{};
};

/// @brief A declaration statement may declare multiple identifiers.
struct DeclStmtNode : public StmtNode {
  DeclStmtNode(Location loc, std::vector<NonNullUniquePtr<DeclNode>> decls)
      : StmtNode{loc}, decls{std::move(decls)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  std::vector<NonNullUniquePtr<DeclNode>> decls;
};

/// @brief A variable declaration or definition.
struct VarDeclNode : public DeclNode {
  VarDeclNode(Location loc, std::string id, NonNullUniquePtr<Type> type,
              NullableUniquePtr<ExprNode> init = {})
      : DeclNode{loc, std::move(id), std::move(type)}, init{std::move(init)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  /// @brief Returns true if this declaration is a definition.
  /// @note Without tentative definitions, only `extern` without an initializer
  /// is a pure declaration.
  bool IsDefinition() const noexcept {
    return storage_class != StorageClass::kExtern || !!init;
  }

  NullableUniquePtr<ExprNode> init;
  StorageDuration storage_duration = StorageDuration::kAutomatic;
};

/// @brief This holds the declaration of struct or union type.
struct RecordDeclNode : public DeclNode {
  RecordDeclNode(Location loc, std::string id, NonNullUniquePtr<Type> type,
                 std::vector<NonNullUniquePtr<FieldNode>> fields)
      : DeclNode{loc, std::move(id), std::move(type)},
        fields{std::move(fields)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  bool IsDefinition() const noexcept {
    return !fields.empty();
  }

  std::vector<NonNullUniquePtr<FieldNode>> fields;
};

/// @brief A field in a struct or an union.
struct FieldNode : public DeclNode {
  using DeclNode::DeclNode;

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;
};

/// @brief An enumeration constant in an enumeration.
struct EnumConstDeclNode : public DeclNode {
  EnumConstDeclNode(Location loc, std::string id,
                    NullableUniquePtr<ExprNode> val_expr = {})
      : DeclNode{loc, std::move(id), MakeNonNullUniquePtr<Int32Type>()},
        val_expr{std::move(val_expr)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  NullableUniquePtr<ExprNode> val_expr;
  std::optional<int> val;
};

/// @brief This holds the declaration of enumeration type.
struct EnumDeclNode : public DeclNode {
  EnumDeclNode(Location loc, std::string id, NonNullUniquePtr<Type> type,
               std::vector<NonNullUniquePtr<EnumConstDeclNode>> enum_consts)
      : DeclNode{loc, std::move(id), std::move(type)},
        enum_consts{std::move(enum_consts)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  std::vector<NonNullUniquePtr<EnumConstDeclNode>> enum_consts;
};

struct FuncDeclNode : public DeclNode {
  FuncDeclNode(Location loc, std::string id,
               std::vector<NonNullUniquePtr<ParamNode>> parameters,
               NonNullUniquePtr<Type> type,
               NullableUniquePtr<CompoundStmtNode> body)
      : DeclNode{loc, std::move(id), std::move(type)},
        parameters{std::move(parameters)},
        body{std::move(body)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  bool IsDefinition() const noexcept {
    return !!body;
  }

  std::vector<NonNullUniquePtr<ParamNode>> parameters;
  NullableUniquePtr<CompoundStmtNode> body;
};

struct ParamNode : public VarDeclNode {
  /// @note A parameter cannot have an initializer.
  ParamNode(Location loc, std::string id, NonNullUniquePtr<Type> type)
      : VarDeclNode{loc, std::move(id), std::move(type)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;
};

/// @brief A loop initialization can be either a declaration or an expression.
struct LoopInitNode : public AstNode {
  LoopInitNode(
      Location loc,
      std::variant<NonNullUniquePtr<DeclStmtNode>, NonNullUniquePtr<ExprNode>>
          clause)
      : AstNode{loc}, clause{std::move(clause)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  std::variant<NonNullUniquePtr<DeclStmtNode>, NonNullUniquePtr<ExprNode>>
      clause;
};

struct CompoundStmtNode : public StmtNode {
  CompoundStmtNode(Location loc, std::vector<NonNullUniquePtr<StmtNode>> stmts)
      : StmtNode{loc}, stmts{std::move(stmts)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  std::vector<NonNullUniquePtr<StmtNode>> stmts;
};

/// @brief An external declaration can be a definition of a function or an
/// object.
struct ExternDeclNode : public AstNode {
  ExternDeclNode(Location loc, std::variant<NonNullUniquePtr<FuncDeclNode>,
                                            NonNullUniquePtr<DeclStmtNode>>
                                   decl)
      : AstNode{loc}, decl{std::move(decl)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  std::variant<NonNullUniquePtr<FuncDeclNode>, NonNullUniquePtr<DeclStmtNode>>
      decl;
};

/// @brief A translation unit, which the compiler handles individually,
/// representing a high-level entity in the compilation process.
struct TransUnitNode : public AstNode {
  /// @note vector of move-only elements are move-only
  TransUnitNode(Location loc,
                std::vector<NonNullUniquePtr<ExternDeclNode>> extern_decls)
      : AstNode{loc}, extern_decls{std::move(extern_decls)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  std::vector<NonNullUniquePtr<ExternDeclNode>> extern_decls;
};

struct IfStmtNode : public StmtNode {
  IfStmtNode(Location loc, NonNullUniquePtr<ExprNode> expr,
             NonNullUniquePtr<StmtNode> then,
             NullableUniquePtr<StmtNode> or_else = {})
      : StmtNode{loc},
        predicate{std::move(expr)},
        then{std::move(then)},
        or_else{std::move(or_else)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  NonNullUniquePtr<ExprNode> predicate;
  NonNullUniquePtr<StmtNode> then;
  NullableUniquePtr<StmtNode> or_else;
};

struct WhileStmtNode : public StmtNode {
  WhileStmtNode(Location loc, NonNullUniquePtr<ExprNode> predicate,
                NonNullUniquePtr<StmtNode> loop_body, bool is_do_while = false)
      : StmtNode{loc},
        predicate{std::move(predicate)},
        loop_body{std::move(loop_body)},
        is_do_while{is_do_while} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  NonNullUniquePtr<ExprNode> predicate;
  NonNullUniquePtr<StmtNode> loop_body;
  bool is_do_while;
};

struct ForStmtNode : public StmtNode {
  ForStmtNode(Location loc, NonNullUniquePtr<LoopInitNode> loop_init,
              NonNullUniquePtr<ExprNode> predicate,
              NonNullUniquePtr<ExprNode> step,
              NonNullUniquePtr<StmtNode> loop_body)
      : StmtNode{loc},
        loop_init{std::move(loop_init)},
        predicate{std::move(predicate)},
        step{std::move(step)},
        loop_body{std::move(loop_body)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  NonNullUniquePtr<LoopInitNode> loop_init;
  NonNullUniquePtr<ExprNode> predicate;
  NonNullUniquePtr<ExprNode> step;
  NonNullUniquePtr<StmtNode> loop_body;
};

struct ReturnStmtNode : public StmtNode {
  ReturnStmtNode(Location loc, NullableUniquePtr<ExprNode> expr)
      : StmtNode{loc}, expr{std::move(expr)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  NullableUniquePtr<ExprNode> expr;
};

struct GotoStmtNode : public StmtNode {
  GotoStmtNode(Location loc, std::string label)
      : StmtNode{loc}, label{std::move(label)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  std::string label;
};

struct BreakStmtNode : public StmtNode {
  using StmtNode::StmtNode;

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;
};

struct ContinueStmtNode : public StmtNode {
  using StmtNode::StmtNode;

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;
};

struct SwitchStmtNode : public StmtNode {
  SwitchStmtNode(Location loc, NonNullUniquePtr<ExprNode> ctrl,
                 NonNullUniquePtr<StmtNode> stmt)
      : StmtNode{loc}, ctrl{std::move(ctrl)}, stmt{std::move(stmt)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  /// @brief The expression that controls which case to jump to.
  NonNullUniquePtr<ExprNode> ctrl;
  NonNullUniquePtr<StmtNode> stmt;
};

/// @brief This is an abstract class.
struct LabeledStmtNode  // NOLINT(cppcoreguidelines-special-member-functions)
    : public StmtNode {
  LabeledStmtNode(Location loc, NullableUniquePtr<StmtNode> stmt)
      : StmtNode{loc}, stmt{std::move(stmt)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  /// @note To make the class abstract.
  ~LabeledStmtNode() override = 0;

  NullableUniquePtr<StmtNode> stmt;
};

struct IdLabeledStmtNode : public LabeledStmtNode {
  IdLabeledStmtNode(Location loc, std::string label,
                    NullableUniquePtr<StmtNode> stmt)
      : LabeledStmtNode{loc, std::move(stmt)}, label{std::move(label)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  std::string label;
};

/// @brief A specialized labeled statement with label `case`.
struct CaseStmtNode : public LabeledStmtNode {
  CaseStmtNode(Location loc, NonNullUniquePtr<ExprNode> expr,
               NullableUniquePtr<StmtNode> stmt)
      : LabeledStmtNode{loc, std::move(stmt)}, expr{std::move(expr)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  NonNullUniquePtr<ExprNode> expr;
};

/// @brief A specialized labeled statement with label `default`.
struct DefaultStmtNode : public LabeledStmtNode {
  using LabeledStmtNode::LabeledStmtNode;

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;
};

/// @note Any expression can be turned into a statement by adding a semicolon
/// to the end of the expression.
struct ExprStmtNode : public StmtNode {
  ExprStmtNode(Location loc, NonNullUniquePtr<ExprNode> expr)
      : StmtNode{loc}, expr{std::move(expr)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  NonNullUniquePtr<ExprNode> expr;
};

/// @brief An initializer list initializes members in array, struct or union.
struct InitListExprNode : public ExprNode {
  InitListExprNode(Location loc, std::vector<NonNullUniquePtr<ExprNode>> inits)
      : ExprNode{loc}, inits{std::move(inits)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  std::vector<NonNullUniquePtr<ExprNode>> inits;
};

/// @note Only appears in for statement's expressions and null statement.
struct NullExprNode : public ExprNode {
  using ExprNode::ExprNode;

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;
};

/// @note This is an abstract class.
struct ConstExprNode  // NOLINT(cppcoreguidelines-special-member-functions)
    : public ExprNode {
  using ExprNode::ExprNode;

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  /// @note To make the class abstract.
  ~ConstExprNode() override = 0;
};

struct IdExprNode : public ExprNode {
  IdExprNode(Location loc, std::string id) : ExprNode{loc}, id{std::move(id)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  std::string id;
  /// @brief Not null if it is a constant expression such as an enumeration
  /// constant.
  NullableUniquePtr<ConstExprNode> const_expr;
  /// @brief The declaration that declares this id.
  const VarDeclNode* decl_ref = nullptr;
};

struct IntConstExprNode : public ConstExprNode {
  IntConstExprNode(Location loc, std::int64_t val)
      : ConstExprNode{loc}, val{val} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  std::int64_t val;
};

struct StrLiteralExprNode : public ExprNode {
  StrLiteralExprNode(Location loc, std::string val)
      : ExprNode{loc}, val{std::move(val)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  std::string val;
};

/// @brief An array subscripting expression.
struct ArrSubExprNode : public ExprNode {
  /// @param arr An expression that evaluates to the target array.
  /// @param index An expression that evaluates to the subscription index.
  ArrSubExprNode(Location loc, NonNullUniquePtr<ExprNode> arr,
                 NonNullUniquePtr<ExprNode> index)
      : ExprNode{loc}, arr{std::move(arr)}, index{std::move(index)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  /// @note Doesn't necessarily have to be an `array`.
  NonNullUniquePtr<ExprNode> arr;
  NonNullUniquePtr<ExprNode> index;
};

struct CondExprNode : public ExprNode {
  CondExprNode(Location loc, NonNullUniquePtr<ExprNode> predicate,
               NonNullUniquePtr<ExprNode> then,
               NonNullUniquePtr<ExprNode> or_else)
      : ExprNode{loc},
        predicate{std::move(predicate)},
        then{std::move(then)},
        or_else{std::move(or_else)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  NonNullUniquePtr<ExprNode> predicate;
  NonNullUniquePtr<ExprNode> then;
  NonNullUniquePtr<ExprNode> or_else;
};

struct FuncCallExprNode : public ExprNode {
  FuncCallExprNode(Location loc, NonNullUniquePtr<ExprNode> func_expr,
                   std::vector<NonNullUniquePtr<ExprNode>> args)
      : ExprNode{loc}, func_expr{std::move(func_expr)}, args{std::move(args)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  NonNullUniquePtr<ExprNode> func_expr;
  std::vector<NonNullUniquePtr<ExprNode>> args;
};

/// @brief A postfix arithmetic expression.
struct PostfixArithExprNode : public ExprNode {
  PostfixArithExprNode(Location loc, PostfixOperator op,
                       NonNullUniquePtr<ExprNode> operand)
      : ExprNode{loc}, op{op}, operand{std::move(operand)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  PostfixOperator op;
  NonNullUniquePtr<ExprNode> operand;
};

/// @brief A postfix expression that designates a member of struct or union.
struct RecordMemExprNode : public ExprNode {
  RecordMemExprNode(Location loc, PostfixOperator op,
                    NonNullUniquePtr<ExprNode> expr, std::string id)
      : ExprNode{loc}, op{op}, expr{std::move(expr)}, id{std::move(id)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  PostfixOperator op;
  NonNullUniquePtr<ExprNode> expr;
  std::string id;
};

struct UnaryExprNode : public ExprNode {
  UnaryExprNode(
      Location loc, UnaryOperator op,
      std::variant<NonNullUniquePtr<ExprNode>, NonNullUniquePtr<Type>> operand)
      : ExprNode{loc}, op{op}, operand{std::move(operand)} {
    if (op != UnaryOperator::kSizeof) {
      assert(std::holds_alternative<NonNullUniquePtr<ExprNode>>(this->operand));
    }
  }

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  UnaryOperator op;
  std::variant<NonNullUniquePtr<ExprNode>, NonNullUniquePtr<Type>> operand;
};

struct CastExprNode : public ExprNode {
  CastExprNode(Location loc, NonNullUniquePtr<Type> target_type,
               NonNullUniquePtr<ExprNode> expr)
      : ExprNode{loc}, expr{std::move(expr)} {
    type = std::move(target_type);
  }

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  NonNullUniquePtr<ExprNode> expr;
};

struct BinaryExprNode : public ExprNode {
  BinaryExprNode(Location loc, BinaryOperator op,
                 NonNullUniquePtr<ExprNode> lhs, NonNullUniquePtr<ExprNode> rhs)
      : ExprNode{loc}, op{op}, lhs{std::move(lhs)}, rhs{std::move(rhs)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  BinaryOperator op;
  NonNullUniquePtr<ExprNode> lhs;
  NonNullUniquePtr<ExprNode> rhs;
};

/// @note This is an abstract class.
struct AssignmentExprNode  // NOLINT(cppcoreguidelines-special-member-functions)
    : public ExprNode {
  using ExprNode::ExprNode;

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  /// @note To make the class abstract.
  ~AssignmentExprNode() override = 0;
};

struct SimpleAssignmentExprNode : public AssignmentExprNode {
  SimpleAssignmentExprNode(Location loc, NonNullUniquePtr<ExprNode> lhs,
                           NonNullUniquePtr<ExprNode> rhs)
      : AssignmentExprNode{loc}, lhs{std::move(lhs)}, rhs{std::move(rhs)} {}

  void Accept(NonModifyingVisitor&) const override;
  void Accept(ModifyingVisitor&) override;

  NonNullUniquePtr<ExprNode> lhs;
  NonNullUniquePtr<ExprNode> rhs;
};

#endif  // VITAMINC_INCLUDE_AST_AST_HPP_
