#ifndef VITAMINC_INCLUDE_AST_AST_HPP_
#define VITAMINC_INCLUDE_AST_AST_HPP_

#include <cassert>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "frontend/location.hpp"
#include "support/operator.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

/// @brief The most general base node of the Abstract Syntax Tree.
/// @note This is an abstract class.
struct AstNode {
  enum class NodeKind : std::uint8_t {
    kDeclStmt,
    kVarDecl,
    kRecordDecl,
    kFieldDecl,
    kEnumConstDecl,
    kEnumDecl,
    kFuncDecl,
    kParam,
    kLoopInit,
    kCompoundStmt,
    kExternDecl,
    kTransUnit,
    kIfStmt,
    kWhileStmt,
    kForStmt,
    kReturnStmt,
    kGotoStmt,
    kBreakStmt,
    kContinueStmt,
    kSwitchStmt,
    kIdLabeledStmt,
    kCaseStmt,
    kDefaultStmt,
    kExprStmt,
    kInitListExpr,
    kNullExpr,
    kIdExpr,
    kIntConstExpr,
    kStrLiteralExpr,
    kArrSubExpr,
    kCondExpr,
    kFuncCallExpr,
    kPostfixArithExpr,
    kRecordMemExpr,
    kUnaryExpr,
    kCastExpr,
    kBinaryExpr,
    kSimpleAssignmentExpr,
  };

  /// @note To make the class abstract.
  virtual ~AstNode() = 0;

  AstNode(Location loc, NodeKind kind) : loc{loc}, kind{kind} {}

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
  NodeKind kind;
};

// NOLINTBEGIN(cppcoreguidelines-special-member-functions):
// Since the base class `AstNode` doesn't have a pure virtual destructor,
// subclasses have to mark their destructors as pure virtual again to make the
// class abstract. The destructor is then defined out-of-class using `=
// default`; we do not actually define a custom destructor.

/// @note This is an abstract class.
struct StmtNode : public AstNode {
  using AstNode::AstNode;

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
  DeclNode(Location loc, NodeKind kind, std::string id,
           NonNullUniquePtr<Type> type)
      : AstNode{loc, kind}, id{std::move(id)}, type{std::move(type)} {}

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

  /// @brief The value if the expression is an integer constant expression.
  /// @note Held as `__int128` so every 64-bit signed and unsigned integer
  /// (`[-2^63, 2^64 - 1]`) is represented by its exact mathematical value
  /// without aliasing negative numbers and large unsigned values.
  std::optional<__int128> int_const_val{};
};

/// @brief A declaration statement may declare multiple identifiers.
struct DeclStmtNode : public StmtNode {
  DeclStmtNode(Location loc, std::vector<NonNullUniquePtr<DeclNode>> decls)
      : StmtNode{loc, NodeKind::kDeclStmt}, decls{std::move(decls)} {}

  std::vector<NonNullUniquePtr<DeclNode>> decls;
};

/// @brief A variable declaration or definition.
struct VarDeclNode : public DeclNode {
  VarDeclNode(Location loc, std::string id, NonNullUniquePtr<Type> type,
              NullableUniquePtr<ExprNode> init = {})
      : VarDeclNode{loc, NodeKind::kVarDecl, std::move(id), std::move(type),
                    std::move(init)} {}

  /// @brief Returns true if this declaration is a definition.
  /// @note Without tentative definitions, only `extern` without an initializer
  /// is a pure declaration.
  bool IsDefinition() const noexcept {
    return storage_class != StorageClass::kExtern || !!init;
  }

  NullableUniquePtr<ExprNode> init;
  StorageDuration storage_duration = StorageDuration::kAutomatic;

 protected:
  VarDeclNode(Location loc, NodeKind kind, std::string id,
              NonNullUniquePtr<Type> type,
              NullableUniquePtr<ExprNode> init = {})
      : DeclNode{loc, kind, std::move(id), std::move(type)},
        init{std::move(init)} {}
};

/// @brief A field in a struct or an union.
struct FieldDeclNode : public DeclNode {
  FieldDeclNode(Location loc, std::string id, NonNullUniquePtr<Type> type)
      : DeclNode{loc, NodeKind::kFieldDecl, std::move(id), std::move(type)} {}
};

/// @brief This holds the declaration of struct or union type.
struct RecordDeclNode : public DeclNode {
  RecordDeclNode(Location loc, std::string id, NonNullUniquePtr<Type> type,
                 std::vector<NonNullUniquePtr<DeclNode>> members,
                 bool is_definition)
      : DeclNode{loc, NodeKind::kRecordDecl, std::move(id), std::move(type)},
        members{std::move(members)},
        is_definition{is_definition} {}

  bool IsDefinition() const noexcept {
    return is_definition;
  }

  std::vector<NonNullUniquePtr<DeclNode>> members;
  bool is_definition;
};

/// @brief An enumeration constant in an enumeration.
struct EnumConstDeclNode : public DeclNode {
  EnumConstDeclNode(Location loc, std::string id,
                    NullableUniquePtr<ExprNode> val_expr = {})
      : DeclNode{loc, NodeKind::kEnumConstDecl, std::move(id),
                 MakeNonNullUniquePtr<IntType>()},
        val_expr{std::move(val_expr)} {}

  NullableUniquePtr<ExprNode> val_expr;
  std::optional<int> val;
};

/// @brief This holds the declaration of enumeration type.
struct EnumDeclNode : public DeclNode {
  EnumDeclNode(Location loc, std::string id, NonNullUniquePtr<Type> type,
               std::vector<NonNullUniquePtr<EnumConstDeclNode>> enum_consts)
      : DeclNode{loc, NodeKind::kEnumDecl, std::move(id), std::move(type)},
        enum_consts{std::move(enum_consts)} {}

  std::vector<NonNullUniquePtr<EnumConstDeclNode>> enum_consts;
};

struct ParamNode : public VarDeclNode {
  /// @note A parameter cannot have an initializer.
  ParamNode(Location loc, std::string id, NonNullUniquePtr<Type> type)
      : VarDeclNode{loc, NodeKind::kParam, std::move(id), std::move(type)} {}
};

struct CompoundStmtNode : public StmtNode {
  CompoundStmtNode(Location loc, std::vector<NonNullUniquePtr<StmtNode>> stmts)
      : StmtNode{loc, NodeKind::kCompoundStmt}, stmts{std::move(stmts)} {}

  std::vector<NonNullUniquePtr<StmtNode>> stmts;
};

struct FuncDeclNode : public DeclNode {
  FuncDeclNode(Location loc, std::string id,
               std::vector<NonNullUniquePtr<ParamNode>> parameters,
               NonNullUniquePtr<Type> type,
               NullableUniquePtr<CompoundStmtNode> body)
      : DeclNode{loc, NodeKind::kFuncDecl, std::move(id), std::move(type)},
        parameters{std::move(parameters)},
        body{std::move(body)} {}

  bool IsDefinition() const noexcept {
    return !!body;
  }

  std::vector<NonNullUniquePtr<ParamNode>> parameters;
  NullableUniquePtr<CompoundStmtNode> body;
};

/// @brief A loop initialization can be either a declaration or an expression.
struct LoopInitNode : public AstNode {
  LoopInitNode(
      Location loc,
      std::variant<NonNullUniquePtr<DeclStmtNode>, NonNullUniquePtr<ExprNode>>
          clause)
      : AstNode{loc, NodeKind::kLoopInit}, clause{std::move(clause)} {}

  std::variant<NonNullUniquePtr<DeclStmtNode>, NonNullUniquePtr<ExprNode>>
      clause;
};

/// @brief An external declaration can be a definition of a function or an
/// object.
struct ExternDeclNode : public AstNode {
  ExternDeclNode(Location loc, std::variant<NonNullUniquePtr<FuncDeclNode>,
                                            NonNullUniquePtr<DeclStmtNode>>
                                   decl)
      : AstNode{loc, NodeKind::kExternDecl}, decl{std::move(decl)} {}

  std::variant<NonNullUniquePtr<FuncDeclNode>, NonNullUniquePtr<DeclStmtNode>>
      decl;
};

/// @brief A translation unit, which the compiler handles individually,
/// representing a high-level entity in the compilation process.
struct TransUnitNode : public AstNode {
  /// @note vector of move-only elements are move-only
  TransUnitNode(Location loc,
                std::vector<NonNullUniquePtr<ExternDeclNode>> extern_decls)
      : AstNode{loc, NodeKind::kTransUnit},
        extern_decls{std::move(extern_decls)} {}

  std::vector<NonNullUniquePtr<ExternDeclNode>> extern_decls;
};

struct IfStmtNode : public StmtNode {
  IfStmtNode(Location loc, NonNullUniquePtr<ExprNode> expr,
             NonNullUniquePtr<StmtNode> then,
             NullableUniquePtr<StmtNode> or_else = {})
      : StmtNode{loc, NodeKind::kIfStmt},
        predicate{std::move(expr)},
        then{std::move(then)},
        or_else{std::move(or_else)} {}

  NonNullUniquePtr<ExprNode> predicate;
  NonNullUniquePtr<StmtNode> then;
  NullableUniquePtr<StmtNode> or_else;
};

struct WhileStmtNode : public StmtNode {
  WhileStmtNode(Location loc, NonNullUniquePtr<ExprNode> predicate,
                NonNullUniquePtr<StmtNode> loop_body, bool is_do_while = false)
      : StmtNode{loc, NodeKind::kWhileStmt},
        predicate{std::move(predicate)},
        loop_body{std::move(loop_body)},
        is_do_while{is_do_while} {}

  NonNullUniquePtr<ExprNode> predicate;
  NonNullUniquePtr<StmtNode> loop_body;
  bool is_do_while;
};

struct ForStmtNode : public StmtNode {
  ForStmtNode(Location loc, NonNullUniquePtr<LoopInitNode> loop_init,
              NonNullUniquePtr<ExprNode> predicate,
              NonNullUniquePtr<ExprNode> step,
              NonNullUniquePtr<StmtNode> loop_body)
      : StmtNode{loc, NodeKind::kForStmt},
        loop_init{std::move(loop_init)},
        predicate{std::move(predicate)},
        step{std::move(step)},
        loop_body{std::move(loop_body)} {}

  NonNullUniquePtr<LoopInitNode> loop_init;
  NonNullUniquePtr<ExprNode> predicate;
  NonNullUniquePtr<ExprNode> step;
  NonNullUniquePtr<StmtNode> loop_body;
};

struct ReturnStmtNode : public StmtNode {
  ReturnStmtNode(Location loc, NullableUniquePtr<ExprNode> expr)
      : StmtNode{loc, NodeKind::kReturnStmt}, expr{std::move(expr)} {}

  NullableUniquePtr<ExprNode> expr;
};

struct GotoStmtNode : public StmtNode {
  GotoStmtNode(Location loc, std::string label)
      : StmtNode{loc, NodeKind::kGotoStmt}, label{std::move(label)} {}

  std::string label;
};

struct BreakStmtNode : public StmtNode {
  explicit BreakStmtNode(Location loc) : StmtNode{loc, NodeKind::kBreakStmt} {}
};

struct ContinueStmtNode : public StmtNode {
  explicit ContinueStmtNode(Location loc)
      : StmtNode{loc, NodeKind::kContinueStmt} {}
};

struct SwitchStmtNode : public StmtNode {
  SwitchStmtNode(Location loc, NonNullUniquePtr<ExprNode> ctrl,
                 NonNullUniquePtr<StmtNode> stmt)
      : StmtNode{loc, NodeKind::kSwitchStmt},
        ctrl{std::move(ctrl)},
        stmt{std::move(stmt)} {}

  /// @brief The expression that controls which case to jump to.
  NonNullUniquePtr<ExprNode> ctrl;
  NonNullUniquePtr<StmtNode> stmt;
};

/// @brief This is an abstract class.
struct LabeledStmtNode  // NOLINT(cppcoreguidelines-special-member-functions)
    : public StmtNode {
  LabeledStmtNode(Location loc, NodeKind kind, NullableUniquePtr<StmtNode> stmt)
      : StmtNode{loc, kind}, stmt{std::move(stmt)} {}

  /// @note To make the class abstract.
  ~LabeledStmtNode() override = 0;

  NullableUniquePtr<StmtNode> stmt;
};

struct IdLabeledStmtNode : public LabeledStmtNode {
  IdLabeledStmtNode(Location loc, std::string label,
                    NullableUniquePtr<StmtNode> stmt)
      : LabeledStmtNode{loc, NodeKind::kIdLabeledStmt, std::move(stmt)},
        label{std::move(label)} {}

  std::string label;
};

/// @brief A specialized labeled statement with label `case`.
struct CaseStmtNode : public LabeledStmtNode {
  CaseStmtNode(Location loc, NonNullUniquePtr<ExprNode> expr,
               NullableUniquePtr<StmtNode> stmt)
      : LabeledStmtNode{loc, NodeKind::kCaseStmt, std::move(stmt)},
        expr{std::move(expr)} {}

  NonNullUniquePtr<ExprNode> expr;
};

/// @brief A specialized labeled statement with label `default`.
struct DefaultStmtNode : public LabeledStmtNode {
  DefaultStmtNode(Location loc, NullableUniquePtr<StmtNode> stmt)
      : LabeledStmtNode{loc, NodeKind::kDefaultStmt, std::move(stmt)} {}
};

/// @note Any expression can be turned into a statement by adding a semicolon
/// to the end of the expression.
struct ExprStmtNode : public StmtNode {
  ExprStmtNode(Location loc, NonNullUniquePtr<ExprNode> expr)
      : StmtNode{loc, NodeKind::kExprStmt}, expr{std::move(expr)} {}

  NonNullUniquePtr<ExprNode> expr;
};

/// @brief An initializer list initializes members in array, struct or union.
struct InitListExprNode : public ExprNode {
  InitListExprNode(Location loc, std::vector<NonNullUniquePtr<ExprNode>> inits)
      : ExprNode{loc, NodeKind::kInitListExpr}, inits{std::move(inits)} {}

  std::vector<NonNullUniquePtr<ExprNode>> inits;
};

/// @note Only appears in for statement's expressions and null statement.
struct NullExprNode : public ExprNode {
  explicit NullExprNode(Location loc) : ExprNode{loc, NodeKind::kNullExpr} {}
};

/// @note This is an abstract class.
struct ConstExprNode  // NOLINT(cppcoreguidelines-special-member-functions)
    : public ExprNode {
  using ExprNode::ExprNode;

  /// @note To make the class abstract.
  ~ConstExprNode() override = 0;
};

struct IdExprNode : public ExprNode {
  IdExprNode(Location loc, std::string id)
      : ExprNode{loc, NodeKind::kIdExpr}, id{std::move(id)} {}

  std::string id;
  /// @brief Not null if it is a constant expression such as an enumeration
  /// constant.
  NullableUniquePtr<ConstExprNode> const_expr;
  /// @brief The declaration that declares this id.
  const VarDeclNode* decl_ref = nullptr;
};

enum class IntegerSuffix : std::uint8_t {
  kNone,
  kUnsigned,
  kLong,
  kUnsignedLong,
  kLongLong,
  kUnsignedLongLong,
};

struct IntConstExprNode : public ConstExprNode {
  IntConstExprNode(Location loc, __int128 val,
                   IntegerSuffix suffix = IntegerSuffix::kNone)
      : ConstExprNode{loc, NodeKind::kIntConstExpr}, val{val}, suffix{suffix} {}

  /// @brief The integer constant value.
  /// @note Held as `__int128` so both signed and unsigned 64-bit values
  /// (`[-2^63, 2^64 - 1]`) are represented by their exact mathematical value.
  __int128 val;
  IntegerSuffix suffix;
};

struct StrLiteralExprNode : public ExprNode {
  StrLiteralExprNode(Location loc, std::string val)
      : ExprNode{loc, NodeKind::kStrLiteralExpr}, val{std::move(val)} {}

  std::string val;
};

/// @brief An array subscripting expression.
struct ArrSubExprNode : public ExprNode {
  /// @param arr An expression that evaluates to the target array.
  /// @param index An expression that evaluates to the subscription index.
  ArrSubExprNode(Location loc, NonNullUniquePtr<ExprNode> arr,
                 NonNullUniquePtr<ExprNode> index)
      : ExprNode{loc, NodeKind::kArrSubExpr},
        arr{std::move(arr)},
        index{std::move(index)} {}

  /// @note Doesn't necessarily have to be an `array`.
  NonNullUniquePtr<ExprNode> arr;
  NonNullUniquePtr<ExprNode> index;
};

struct CondExprNode : public ExprNode {
  CondExprNode(Location loc, NonNullUniquePtr<ExprNode> predicate,
               NonNullUniquePtr<ExprNode> then,
               NonNullUniquePtr<ExprNode> or_else)
      : ExprNode{loc, NodeKind::kCondExpr},
        predicate{std::move(predicate)},
        then{std::move(then)},
        or_else{std::move(or_else)} {}

  NonNullUniquePtr<ExprNode> predicate;
  NonNullUniquePtr<ExprNode> then;
  NonNullUniquePtr<ExprNode> or_else;
};

struct FuncCallExprNode : public ExprNode {
  FuncCallExprNode(Location loc, NonNullUniquePtr<ExprNode> func_expr,
                   std::vector<NonNullUniquePtr<ExprNode>> args)
      : ExprNode{loc, NodeKind::kFuncCallExpr},
        func_expr{std::move(func_expr)},
        args{std::move(args)} {}

  NonNullUniquePtr<ExprNode> func_expr;
  std::vector<NonNullUniquePtr<ExprNode>> args;
};

/// @brief A postfix arithmetic expression.
struct PostfixArithExprNode : public ExprNode {
  PostfixArithExprNode(Location loc, PostfixOperator op,
                       NonNullUniquePtr<ExprNode> operand)
      : ExprNode{loc, NodeKind::kPostfixArithExpr},
        op{op},
        operand{std::move(operand)} {}

  PostfixOperator op;
  NonNullUniquePtr<ExprNode> operand;
};

/// @brief A postfix expression that designates a member of struct or union.
struct RecordMemExprNode : public ExprNode {
  RecordMemExprNode(Location loc, PostfixOperator op,
                    NonNullUniquePtr<ExprNode> expr, std::string id)
      : ExprNode{loc, NodeKind::kRecordMemExpr},
        op{op},
        expr{std::move(expr)},
        id{std::move(id)} {}

  PostfixOperator op;
  NonNullUniquePtr<ExprNode> expr;
  std::string id;
};

struct UnaryExprNode : public ExprNode {
  UnaryExprNode(
      Location loc, UnaryOperator op,
      std::variant<NonNullUniquePtr<ExprNode>, NonNullUniquePtr<Type>> operand)
      : ExprNode{loc, NodeKind::kUnaryExpr},
        op{op},
        operand{std::move(operand)} {
    if (op != UnaryOperator::kSizeof) {
      assert(std::holds_alternative<NonNullUniquePtr<ExprNode>>(this->operand));
    }
  }

  UnaryOperator op;
  std::variant<NonNullUniquePtr<ExprNode>, NonNullUniquePtr<Type>> operand;
};

struct CastExprNode : public ExprNode {
  CastExprNode(Location loc, NonNullUniquePtr<Type> target_type,
               NonNullUniquePtr<ExprNode> expr)
      : ExprNode{loc, NodeKind::kCastExpr}, expr{std::move(expr)} {
    type = std::move(target_type);
  }

  NonNullUniquePtr<ExprNode> expr;
};

struct BinaryExprNode : public ExprNode {
  BinaryExprNode(Location loc, BinaryOperator op,
                 NonNullUniquePtr<ExprNode> lhs, NonNullUniquePtr<ExprNode> rhs)
      : ExprNode{loc, NodeKind::kBinaryExpr},
        op{op},
        lhs{std::move(lhs)},
        rhs{std::move(rhs)} {}

  BinaryOperator op;
  NonNullUniquePtr<ExprNode> lhs;
  NonNullUniquePtr<ExprNode> rhs;
};

/// @note This is an abstract class.
struct AssignmentExprNode  // NOLINT(cppcoreguidelines-special-member-functions)
    : public ExprNode {
  using ExprNode::ExprNode;

  /// @note To make the class abstract.
  ~AssignmentExprNode() override = 0;
};

struct SimpleAssignmentExprNode : public AssignmentExprNode {
  SimpleAssignmentExprNode(Location loc, NonNullUniquePtr<ExprNode> lhs,
                           NonNullUniquePtr<ExprNode> rhs)
      : AssignmentExprNode{loc, NodeKind::kSimpleAssignmentExpr},
        lhs{std::move(lhs)},
        rhs{std::move(rhs)} {}

  NonNullUniquePtr<ExprNode> lhs;
  NonNullUniquePtr<ExprNode> rhs;
};

#endif  // VITAMINC_INCLUDE_AST_AST_HPP_
