#include "ast/ast_dumper.hpp"

#include <iostream>
#include <memory>
#include <string>
#include <type_traits>
#include <variant>

#include "ast/ast.hpp"
#include "frontend/location.hpp"
#include "support/operator.hpp"
#include "support/type.hpp"

namespace {

std::string GetBinaryOperator(BinaryOperator op) {
  switch (op) {
    case BinaryOperator::kAdd:
      return "+";
    case BinaryOperator::kSub:
      return "-";
    case BinaryOperator::kMul:
      return "*";
    case BinaryOperator::kDiv:
      return "/";
    case BinaryOperator::kMod:
      return "%";
    case BinaryOperator::kGt:
      return ">";
    case BinaryOperator::kGte:
      return ">=";
    case BinaryOperator::kLt:
      return "<";
    case BinaryOperator::kLte:
      return "<=";
    case BinaryOperator::kEq:
      return "==";
    case BinaryOperator::kNeq:
      return "!=";
    case BinaryOperator::kAnd:
      return "&";
    case BinaryOperator::kXor:
      return "^";
    case BinaryOperator::kOr:
      return "|";
    case BinaryOperator::kShl:
      return "<<";
    case BinaryOperator::kShr:
      return ">>";
    case BinaryOperator::kLand:
      return "&&";
    case BinaryOperator::kLor:
      return "||";
    case BinaryOperator::kComma:
      return ",";
    default:
      return "Unknown";
  }
}

std::string GetUnaryOperator(UnaryOperator op) {
  switch (op) {
    case UnaryOperator::kIncr:
      return "++";
    case UnaryOperator::kDecr:
      return "--";
    case UnaryOperator::kPos:
      return "+";
    case UnaryOperator::kNeg:
      return "-";
    case UnaryOperator::kNot:
      return "!";
    case UnaryOperator::kAddr:
      return "&";
    case UnaryOperator::kDeref:
      return "*";
    case UnaryOperator::kBitComp:
      return "~";
    case UnaryOperator::kSizeof:
      return "sizeof";
    default:
      return "Unknown";
  }
}

std::string GetPostfixOperator(PostfixOperator op) {
  switch (op) {
    case PostfixOperator::kIncr:
      return "++";
    case PostfixOperator::kDecr:
      return "--";
    case PostfixOperator::kDot:
      return ".";
    case PostfixOperator::kArrow:
      return "->";
    default:
      return "Unknown";
  }
}

/// @note Includes a leading space if `decl` has an explicit storage class.
std::string GetStorageClass(const DeclNode& decl) {
  switch (decl.storage_class) {
    case StorageClass::kNone:
      return "";
    case StorageClass::kExtern:
      return " extern";
    case StorageClass::kStatic:
      return " static";
    default:
      assert(false);
  }
}

}  // namespace

void AstDumper::Visit(const DeclStmtNode& decl_stmt) {
  std::cout << indenter_.Indent() << "DeclStmt <" << decl_stmt.loc << ">\n";
  indenter_.IncreaseLevel();
  for (const auto& decl : decl_stmt.decls) {
    decl->Accept(*this);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const VarDeclNode& decl) {
  std::cout << indenter_.Indent() << "VarDecl <" << decl.loc << "> " << decl.id
            << ": " << decl.type->ToString() << GetStorageClass(decl) << '\n';

  if (decl.init) {
    indenter_.IncreaseLevel();
    decl.init->Accept(*this);
    indenter_.DecreaseLevel();
  }
}

void AstDumper::Visit(const ArrDeclNode& arr_decl) {
  std::cout << indenter_.Indent() << "ArrDecl <" << arr_decl.loc << "> "
            << arr_decl.id << ": " << arr_decl.type->ToString()
            << GetStorageClass(arr_decl) << '\n';

  if (arr_decl.init) {
    indenter_.IncreaseLevel();
    arr_decl.init->Accept(*this);
    indenter_.DecreaseLevel();
  }
}

void AstDumper::Visit(const RecordDeclNode& record_decl) {
  std::cout << indenter_.Indent() << "RecordDecl <" << record_decl.loc << "> "
            << record_decl.type->ToString() << GetStorageClass(record_decl);
  if (record_decl.is_definition) {
    std::cout << " definition";
  }
  std::cout << '\n';

  indenter_.IncreaseLevel();
  for (const auto& field : record_decl.fields) {
    field->Accept(*this);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const RecordVarDeclNode& record_decl) {
  std::cout << indenter_.Indent() << "RecordVarDecl <" << record_decl.loc
            << "> " << record_decl.id << ": " << record_decl.type->ToString()
            << GetStorageClass(record_decl) << '\n';

  if (record_decl.init) {
    indenter_.IncreaseLevel();
    record_decl.init->Accept(*this);
    indenter_.DecreaseLevel();
  }
}

void AstDumper::Visit(const FieldNode& field) {
  std::cout << indenter_.Indent() << "Field <" << field.loc << "> " << field.id
            << ": " << field.type->ToString() << '\n';
}

void AstDumper::Visit(const EnumDeclNode& enum_decl) {
  std::cout << indenter_.Indent() << "EnumDecl <" << enum_decl.loc << "> "
            << enum_decl.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  for (const auto& enum_const_decl : enum_decl.enum_consts) {
    enum_const_decl->Accept(*this);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const EnumConstDeclNode& enum_const_decl) {
  std::cout << indenter_.Indent() << "EnumConstDecl <" << enum_const_decl.loc
            << "> " << enum_const_decl.id << ": "
            << enum_const_decl.type->ToString() << '\n';
  if (enum_const_decl.val_expr) {
    indenter_.IncreaseLevel();
    enum_const_decl.val_expr->Accept(*this);
    indenter_.DecreaseLevel();
  }
}

void AstDumper::Visit(const FuncDeclNode& func_decl) {
  std::cout << indenter_.Indent() << "FuncDecl <" << func_decl.loc << "> "
            << func_decl.id << ": " << func_decl.type->ToString()
            << GetStorageClass(func_decl);
  if (func_decl.is_definition) {
    std::cout << " definition";
  }
  std::cout << '\n';

  indenter_.IncreaseLevel();
  for (const auto& parameter : func_decl.parameters) {
    parameter->Accept(*this);
  }
  if (func_decl.is_definition) {
    func_decl.body->Accept(*this);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const ParamNode& parameter) {
  std::cout << indenter_.Indent() << "Param <" << parameter.loc << "> "
            << parameter.id << ": " << parameter.type->ToString() << '\n';
}

void AstDumper::Visit(const LoopInitNode& loop_init) {
  std::cout << indenter_.Indent() << "LoopInit <" << loop_init.loc << ">\n";
  indenter_.IncreaseLevel();
  std::visit([this](auto&& clause) { clause->Accept(*this); },
             loop_init.clause);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const CompoundStmtNode& compound_stmt) {
  std::cout << indenter_.Indent() << "CompoundStmt <" << compound_stmt.loc
            << ">\n";
  indenter_.IncreaseLevel();
  for (const auto& stmt : compound_stmt.stmts) {
    stmt->Accept(*this);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const ExternDeclNode& extern_decl) {
  std::cout << indenter_.Indent() << "ExternDecl <" << extern_decl.loc << ">\n";
  indenter_.IncreaseLevel();
  std::visit([this](auto&& extern_decl) { extern_decl->Accept(*this); },
             extern_decl.decl);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const TransUnitNode& trans_unit) {
  std::cout << indenter_.Indent() << "TransUnit <" << trans_unit.loc << ">\n";
  indenter_.IncreaseLevel();
  for (const auto& extern_decl : trans_unit.extern_decls) {
    extern_decl->Accept(*this);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const IfStmtNode& if_stmt) {
  std::cout << indenter_.Indent() << "IfStmt <" << if_stmt.loc << ">\n";
  indenter_.IncreaseLevel();
  if_stmt.predicate->Accept(*this);
  std::cout << indenter_.Indent() << "// Then\n";
  if_stmt.then->Accept(*this);
  indenter_.DecreaseLevel();
  if (if_stmt.or_else) {
    indenter_.IncreaseLevel();
    std::cout << indenter_.Indent() << "// Else\n";
    if_stmt.or_else->Accept(*this);
    indenter_.DecreaseLevel();
  }
}

void AstDumper::Visit(const WhileStmtNode& while_stmt) {
  std::cout << indenter_.Indent() << "WhileStmt <" << while_stmt.loc << ">\n";
  if (while_stmt.is_do_while) {
    indenter_.IncreaseLevel();
    std::cout << indenter_.Indent() << "// Do\n";
    while_stmt.loop_body->Accept(*this);
    indenter_.DecreaseLevel();
  }
  indenter_.IncreaseLevel();
  std::cout << indenter_.Indent() << "// While\n";
  while_stmt.predicate->Accept(*this);
  if (!while_stmt.is_do_while) {
    std::cout << indenter_.Indent() << "// Body\n";
    while_stmt.loop_body->Accept(*this);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const ForStmtNode& for_stmt) {
  std::cout << indenter_.Indent() << "ForStmt <" << for_stmt.loc << ">\n";
  indenter_.IncreaseLevel();
  for_stmt.loop_init->Accept(*this);
  for_stmt.predicate->Accept(*this);
  for_stmt.step->Accept(*this);
  for_stmt.loop_body->Accept(*this);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const ReturnStmtNode& ret_stmt) {
  std::cout << indenter_.Indent() << "ReturnStmt <" << ret_stmt.loc << ">\n";
  if (ret_stmt.expr) {
    indenter_.IncreaseLevel();
    ret_stmt.expr->Accept(*this);
    indenter_.DecreaseLevel();
  }
}

void AstDumper::Visit(const GotoStmtNode& goto_stmt) {
  std::cout << indenter_.Indent() << "GotoStmt <" << goto_stmt.loc << "> "
            << goto_stmt.label << '\n';
}

void AstDumper::Visit(const BreakStmtNode& break_stmt) {
  std::cout << indenter_.Indent() << "BreakStmt <" << break_stmt.loc << ">\n";
}

void AstDumper::Visit(const ContinueStmtNode& continue_stmt) {
  std::cout << indenter_.Indent() << "ContinueStmt <" << continue_stmt.loc
            << ">\n";
}

void AstDumper::Visit(const SwitchStmtNode& switch_stmt) {
  std::cout << indenter_.Indent() << "SwitchStmt <" << switch_stmt.loc << ">\n";
  indenter_.IncreaseLevel();
  switch_stmt.ctrl->Accept(*this);
  switch_stmt.stmt->Accept(*this);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const IdLabeledStmtNode& id_labeled_stmt) {
  std::cout << indenter_.Indent() << "IdLabeledStmt <" << id_labeled_stmt.loc
            << "> " << id_labeled_stmt.label << '\n';
  indenter_.IncreaseLevel();
  id_labeled_stmt.stmt->Accept(*this);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const CaseStmtNode& case_stmt) {
  std::cout << indenter_.Indent() << "CaseStmt <" << case_stmt.loc << ">\n";
  indenter_.IncreaseLevel();
  case_stmt.expr->Accept(*this);
  case_stmt.stmt->Accept(*this);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const DefaultStmtNode& default_stmt) {
  std::cout << indenter_.Indent() << "DefaultStmt <" << default_stmt.loc
            << ">\n";
  indenter_.IncreaseLevel();
  default_stmt.stmt->Accept(*this);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const ExprStmtNode& expr_stmt) {
  std::cout << indenter_.Indent() << "ExprStmt <" << expr_stmt.loc << ">\n";
  indenter_.IncreaseLevel();
  expr_stmt.expr->Accept(*this);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const InitListExprNode& init_expr) {
  std::cout << indenter_.Indent() << "InitListExpr <" << init_expr.loc << "> "
            << init_expr.type->ToString() << "\n";
  indenter_.IncreaseLevel();
  for (const auto& init : init_expr.inits) {
    init->Accept(*this);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const NullExprNode& null_expr) {
  std::cout << indenter_.Indent() << "NullStmt <" << null_expr.loc << ">\n";
}

void AstDumper::Visit(const IdExprNode& id_expr) {
  std::cout << indenter_.Indent() << "IdExpr <" << id_expr.loc << "> "
            << id_expr.id << ": " << id_expr.type->ToString() << '\n';
  if (id_expr.const_expr) {
    indenter_.IncreaseLevel();
    id_expr.const_expr->Accept(*this);
    indenter_.DecreaseLevel();
  }
}

void AstDumper::Visit(const IntConstExprNode& int_expr) {
  std::cout << indenter_.Indent() << "IntConstExpr <" << int_expr.loc << "> "
            << int_expr.val << ": " << int_expr.type->ToString() << '\n';
}

void AstDumper::Visit(const StrLiteralExprNode& str_expr) {
  auto escape_str = [](const std::string& str) {
    std::string escaped;
    for (char c : str) {
      switch (c) {
        case '\a':
          escaped += "\\a";
          break;
        case '\b':
          escaped += "\\b";
          break;
        case '\f':
          escaped += "\\f";
          break;
        case '\n':
          escaped += "\\n";
          break;
        case '\r':
          escaped += "\\r";
          break;
        case '\t':
          escaped += "\\t";
          break;
        case '\v':
          escaped += "\\v";
          break;
        case '\\':
          escaped += "\\\\";
          break;
        case '"':
          escaped += "\\\"";
          break;
        case '\0':
          escaped += "\\0";
          break;
        default:
          escaped += c;
          break;
      }
    }
    return escaped;
  };
  std::cout << indenter_.Indent() << "StrLiteralExpr <" << str_expr.loc
            << "> \"" << escape_str(str_expr.val)
            << "\": " << str_expr.type->ToString() << '\n';
}

void AstDumper::Visit(const ArgExprNode& arg_expr) {
  std::cout << indenter_.Indent() << "ArgExpr <" << arg_expr.loc << "> "
            << arg_expr.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  arg_expr.arg->Accept(*this);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const ArrSubExprNode& arr_sub_expr) {
  std::cout << indenter_.Indent() << "ArrSubExpr <" << arr_sub_expr.loc << "> "
            << arr_sub_expr.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  arr_sub_expr.arr->Accept(*this);
  arr_sub_expr.index->Accept(*this);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const CondExprNode& cond_expr) {
  std::cout << indenter_.Indent() << "CondExpr <" << cond_expr.loc << "> "
            << cond_expr.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  cond_expr.predicate->Accept(*this);
  cond_expr.then->Accept(*this);
  cond_expr.or_else->Accept(*this);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const FuncCallExprNode& call_expr) {
  std::cout << indenter_.Indent() << "FuncCallExpr <" << call_expr.loc << "> "
            << call_expr.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  call_expr.func_expr->Accept(*this);
  for (const auto& arg : call_expr.args) {
    arg->Accept(*this);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const PostfixArithExprNode& postfix_expr) {
  std::cout << indenter_.Indent() << "PostfixArithExpr <" << postfix_expr.loc
            << "> " << postfix_expr.type->ToString() << " "
            << GetPostfixOperator(postfix_expr.op) << '\n';
  indenter_.IncreaseLevel();
  postfix_expr.operand->Accept(*this);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const RecordMemExprNode& mem_expr) {
  std::cout << indenter_.Indent() << "RecordMemExpr <" << mem_expr.loc << "> "
            << GetPostfixOperator(mem_expr.op) << mem_expr.id << ": "
            << mem_expr.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  mem_expr.expr->Accept(*this);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const UnaryExprNode& unary_expr) {
  std::cout << indenter_.Indent() << "UnaryExpr <" << unary_expr.loc << "> "
            << unary_expr.type->ToString() << " "
            << GetUnaryOperator(unary_expr.op) << '\n';
  indenter_.IncreaseLevel();
  std::visit(
      [this](auto&& operand) {
        using T = std::decay_t<decltype(operand)>;
        if constexpr (std::is_same_v<T, std::unique_ptr<ExprNode>>) {
          operand->Accept(*this);
        } else if constexpr (std::is_same_v<T, std::unique_ptr<Type>>) {
          std::cout << indenter_.Indent() << operand->ToString() << '\n';
        }
      },
      unary_expr.operand);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const CastExprNode& cast_expr) {
  std::cout << indenter_.Indent() << "CastExpr <" << cast_expr.loc << "> "
            << cast_expr.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  cast_expr.expr->Accept(*this);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const BinaryExprNode& bin_expr) {
  std::cout << indenter_.Indent() << "BinaryExpr <" << bin_expr.loc << "> "
            << bin_expr.type->ToString() << " "
            << GetBinaryOperator(bin_expr.op) << '\n';
  indenter_.IncreaseLevel();
  bin_expr.lhs->Accept(*this);
  bin_expr.rhs->Accept(*this);
  indenter_.DecreaseLevel();
}

void AstDumper::Visit(const SimpleAssignmentExprNode& assign_expr) {
  std::cout << indenter_.Indent() << "SimpleAssignmentExpr <" << assign_expr.loc
            << "> " << assign_expr.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  assign_expr.lhs->Accept(*this);
  assign_expr.rhs->Accept(*this);
  indenter_.DecreaseLevel();
}
