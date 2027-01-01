#include "ast/ast_dumper.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <type_traits>
#include <variant>

#include "ast/ast.hpp"
#include "frontend/location.hpp"
#include "support/operator.hpp"
#include "support/type.hpp"
#include "support/unique_ptr.hpp"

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

void AstDumper::VisitDeclStmt(const DeclStmtNode& decl_stmt) {
  std::cout << indenter_.Indent() << "DeclStmt <" << decl_stmt.loc << ">\n";
  indenter_.IncreaseLevel();
  for (const auto& decl : decl_stmt.decls) {
    Visit(*decl);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::VisitVarDecl(const VarDeclNode& decl) {
  std::cout << indenter_.Indent() << "VarDecl <" << decl.loc << "> " << decl.id
            << ": " << decl.type->ToString() << GetStorageClass(decl) << '\n';

  if (decl.init) {
    indenter_.IncreaseLevel();
    Visit(*decl.init);
    indenter_.DecreaseLevel();
  }
}

void AstDumper::VisitRecordDecl(const RecordDeclNode& record_decl) {
  std::cout << indenter_.Indent() << "RecordDecl <" << record_decl.loc << "> "
            << record_decl.type->ToString() << GetStorageClass(record_decl);
  if (record_decl.IsDefinition()) {
    std::cout << " definition";
  }
  std::cout << '\n';

  indenter_.IncreaseLevel();
  for (const auto& member : record_decl.members) {
    Visit(*member);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::VisitFieldDecl(const FieldDeclNode& field) {
  std::cout << indenter_.Indent() << "FieldDecl <" << field.loc << "> "
            << field.id << ": " << field.type->ToString() << '\n';
}

void AstDumper::VisitEnumDecl(const EnumDeclNode& enum_decl) {
  std::cout << indenter_.Indent() << "EnumDecl <" << enum_decl.loc << "> "
            << enum_decl.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  for (const auto& enum_const_decl : enum_decl.enum_consts) {
    Visit(*enum_const_decl);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::VisitEnumConstDecl(const EnumConstDeclNode& enum_const_decl) {
  std::cout << indenter_.Indent() << "EnumConstDecl <" << enum_const_decl.loc
            << "> " << enum_const_decl.id << ": "
            << enum_const_decl.type->ToString() << '\n';
  if (enum_const_decl.val_expr) {
    indenter_.IncreaseLevel();
    Visit(*enum_const_decl.val_expr);
    indenter_.DecreaseLevel();
  }
}

void AstDumper::VisitFuncDecl(const FuncDeclNode& func_decl) {
  std::cout << indenter_.Indent() << "FuncDecl <" << func_decl.loc << "> "
            << func_decl.id << ": " << func_decl.type->ToString()
            << GetStorageClass(func_decl);
  if (func_decl.IsDefinition()) {
    std::cout << " definition";
  }
  std::cout << '\n';

  indenter_.IncreaseLevel();
  for (const auto& parameter : func_decl.parameters) {
    Visit(*parameter);
  }
  if (func_decl.IsDefinition()) {
    Visit(*func_decl.body);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::VisitParam(const ParamNode& parameter) {
  std::cout << indenter_.Indent() << "Param <" << parameter.loc << "> "
            << parameter.id << ": " << parameter.type->ToString() << '\n';
}

void AstDumper::VisitLoopInit(const LoopInitNode& loop_init) {
  std::cout << indenter_.Indent() << "LoopInit <" << loop_init.loc << ">\n";
  indenter_.IncreaseLevel();
  std::visit([this](auto&& clause) { Visit(*clause); }, loop_init.clause);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitCompoundStmt(const CompoundStmtNode& compound_stmt) {
  std::cout << indenter_.Indent() << "CompoundStmt <" << compound_stmt.loc
            << ">\n";
  indenter_.IncreaseLevel();
  for (const auto& stmt : compound_stmt.stmts) {
    Visit(*stmt);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::VisitExternDecl(const ExternDeclNode& extern_decl) {
  std::cout << indenter_.Indent() << "ExternDecl <" << extern_decl.loc << ">\n";
  indenter_.IncreaseLevel();
  std::visit([this](auto&& extern_decl) { Visit(*extern_decl); },
             extern_decl.decl);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitTransUnit(const TransUnitNode& trans_unit) {
  std::cout << indenter_.Indent() << "TransUnit <" << trans_unit.loc << ">\n";
  indenter_.IncreaseLevel();
  for (const auto& extern_decl : trans_unit.extern_decls) {
    Visit(*extern_decl);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::VisitIfStmt(const IfStmtNode& if_stmt) {
  std::cout << indenter_.Indent() << "IfStmt <" << if_stmt.loc << ">\n";
  indenter_.IncreaseLevel();
  Visit(*if_stmt.predicate);
  std::cout << indenter_.Indent() << "// Then\n";
  Visit(*if_stmt.then);
  indenter_.DecreaseLevel();
  if (if_stmt.or_else) {
    indenter_.IncreaseLevel();
    std::cout << indenter_.Indent() << "// Else\n";
    Visit(*if_stmt.or_else);
    indenter_.DecreaseLevel();
  }
}

void AstDumper::VisitWhileStmt(const WhileStmtNode& while_stmt) {
  std::cout << indenter_.Indent() << "WhileStmt <" << while_stmt.loc << ">\n";
  if (while_stmt.is_do_while) {
    indenter_.IncreaseLevel();
    std::cout << indenter_.Indent() << "// Do\n";
    Visit(*while_stmt.loop_body);
    indenter_.DecreaseLevel();
  }
  indenter_.IncreaseLevel();
  std::cout << indenter_.Indent() << "// While\n";
  Visit(*while_stmt.predicate);
  if (!while_stmt.is_do_while) {
    std::cout << indenter_.Indent() << "// Body\n";
    Visit(*while_stmt.loop_body);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::VisitForStmt(const ForStmtNode& for_stmt) {
  std::cout << indenter_.Indent() << "ForStmt <" << for_stmt.loc << ">\n";
  indenter_.IncreaseLevel();
  Visit(*for_stmt.loop_init);
  Visit(*for_stmt.predicate);
  Visit(*for_stmt.step);
  Visit(*for_stmt.loop_body);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitReturnStmt(const ReturnStmtNode& ret_stmt) {
  std::cout << indenter_.Indent() << "ReturnStmt <" << ret_stmt.loc << ">\n";
  if (ret_stmt.expr) {
    indenter_.IncreaseLevel();
    Visit(*ret_stmt.expr);
    indenter_.DecreaseLevel();
  }
}

void AstDumper::VisitGotoStmt(const GotoStmtNode& goto_stmt) {
  std::cout << indenter_.Indent() << "GotoStmt <" << goto_stmt.loc << "> "
            << goto_stmt.label << '\n';
}

void AstDumper::VisitBreakStmt(const BreakStmtNode& break_stmt) {
  std::cout << indenter_.Indent() << "BreakStmt <" << break_stmt.loc << ">\n";
}

void AstDumper::VisitContinueStmt(const ContinueStmtNode& continue_stmt) {
  std::cout << indenter_.Indent() << "ContinueStmt <" << continue_stmt.loc
            << ">\n";
}

void AstDumper::VisitSwitchStmt(const SwitchStmtNode& switch_stmt) {
  std::cout << indenter_.Indent() << "SwitchStmt <" << switch_stmt.loc << ">\n";
  indenter_.IncreaseLevel();
  Visit(*switch_stmt.ctrl);
  Visit(*switch_stmt.stmt);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitIdLabeledStmt(const IdLabeledStmtNode& id_labeled_stmt) {
  std::cout << indenter_.Indent() << "IdLabeledStmt <" << id_labeled_stmt.loc
            << "> " << id_labeled_stmt.label << '\n';
  indenter_.IncreaseLevel();
  Visit(*id_labeled_stmt.stmt);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitCaseStmt(const CaseStmtNode& case_stmt) {
  std::cout << indenter_.Indent() << "CaseStmt <" << case_stmt.loc << ">\n";
  indenter_.IncreaseLevel();
  Visit(*case_stmt.expr);
  Visit(*case_stmt.stmt);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitDefaultStmt(const DefaultStmtNode& default_stmt) {
  std::cout << indenter_.Indent() << "DefaultStmt <" << default_stmt.loc
            << ">\n";
  indenter_.IncreaseLevel();
  Visit(*default_stmt.stmt);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitExprStmt(const ExprStmtNode& expr_stmt) {
  std::cout << indenter_.Indent() << "ExprStmt <" << expr_stmt.loc << ">\n";
  indenter_.IncreaseLevel();
  Visit(*expr_stmt.expr);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitInitListExpr(const InitListExprNode& init_expr) {
  std::cout << indenter_.Indent() << "InitListExpr <" << init_expr.loc << "> "
            << init_expr.type->ToString() << "\n";
  indenter_.IncreaseLevel();
  for (const auto& init : init_expr.inits) {
    Visit(*init);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::VisitNullExpr(const NullExprNode& null_expr) {
  std::cout << indenter_.Indent() << "NullStmt <" << null_expr.loc << ">\n";
}

void AstDumper::VisitIdExpr(const IdExprNode& id_expr) {
  std::cout << indenter_.Indent() << "IdExpr <" << id_expr.loc << "> "
            << id_expr.id << ": " << id_expr.type->ToString() << '\n';
  if (id_expr.const_expr) {
    indenter_.IncreaseLevel();
    Visit(*id_expr.const_expr);
    indenter_.DecreaseLevel();
  }
}

void AstDumper::VisitIntConstExpr(const IntConstExprNode& int_expr) {
  std::cout << indenter_.Indent() << "IntConstExpr <" << int_expr.loc << "> ";
  if (int_expr.type->IsUnsigned()) {
    std::cout << static_cast<std::uint64_t>(int_expr.val);
  } else {
    std::cout << static_cast<std::int64_t>(int_expr.val);
  }
  std::cout << ": " << int_expr.type->ToString() << '\n';
}

void AstDumper::VisitStrLiteralExpr(const StrLiteralExprNode& str_expr) {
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

void AstDumper::VisitArrSubExpr(const ArrSubExprNode& arr_sub_expr) {
  std::cout << indenter_.Indent() << "ArrSubExpr <" << arr_sub_expr.loc << "> "
            << arr_sub_expr.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  Visit(*arr_sub_expr.arr);
  Visit(*arr_sub_expr.index);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitCondExpr(const CondExprNode& cond_expr) {
  std::cout << indenter_.Indent() << "CondExpr <" << cond_expr.loc << "> "
            << cond_expr.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  Visit(*cond_expr.predicate);
  Visit(*cond_expr.then);
  Visit(*cond_expr.or_else);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitFuncCallExpr(const FuncCallExprNode& call_expr) {
  std::cout << indenter_.Indent() << "FuncCallExpr <" << call_expr.loc << "> "
            << call_expr.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  Visit(*call_expr.func_expr);
  for (const auto& arg : call_expr.args) {
    Visit(*arg);
  }
  indenter_.DecreaseLevel();
}

void AstDumper::VisitPostfixArithExpr(
    const PostfixArithExprNode& postfix_expr) {
  std::cout << indenter_.Indent() << "PostfixArithExpr <" << postfix_expr.loc
            << "> " << postfix_expr.type->ToString() << " "
            << GetPostfixOperator(postfix_expr.op) << '\n';
  indenter_.IncreaseLevel();
  Visit(*postfix_expr.operand);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitRecordMemExpr(const RecordMemExprNode& mem_expr) {
  std::cout << indenter_.Indent() << "RecordMemExpr <" << mem_expr.loc << "> "
            << GetPostfixOperator(mem_expr.op) << mem_expr.id << ": "
            << mem_expr.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  Visit(*mem_expr.expr);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitUnaryExpr(const UnaryExprNode& unary_expr) {
  std::cout << indenter_.Indent() << "UnaryExpr <" << unary_expr.loc << "> "
            << unary_expr.type->ToString() << " "
            << GetUnaryOperator(unary_expr.op) << '\n';
  indenter_.IncreaseLevel();
  std::visit(
      [this](auto&& operand) {
        using T = std::decay_t<decltype(operand)>;
        if constexpr (std::is_same_v<T, NonNullUniquePtr<ExprNode>>) {
          Visit(*operand);
        } else if constexpr (std::is_same_v<T, NonNullUniquePtr<Type>>) {
          std::cout << indenter_.Indent() << operand->ToString() << '\n';
        }
      },
      unary_expr.operand);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitCastExpr(const CastExprNode& cast_expr) {
  std::cout << indenter_.Indent() << "CastExpr <" << cast_expr.loc << "> "
            << cast_expr.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  Visit(*cast_expr.expr);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitBinaryExpr(const BinaryExprNode& bin_expr) {
  std::cout << indenter_.Indent() << "BinaryExpr <" << bin_expr.loc << "> "
            << bin_expr.type->ToString() << " "
            << GetBinaryOperator(bin_expr.op) << '\n';
  indenter_.IncreaseLevel();
  Visit(*bin_expr.lhs);
  Visit(*bin_expr.rhs);
  indenter_.DecreaseLevel();
}

void AstDumper::VisitSimpleAssignmentExpr(
    const SimpleAssignmentExprNode& assign_expr) {
  std::cout << indenter_.Indent() << "SimpleAssignmentExpr <" << assign_expr.loc
            << "> " << assign_expr.type->ToString() << '\n';
  indenter_.IncreaseLevel();
  Visit(*assign_expr.lhs);
  Visit(*assign_expr.rhs);
  indenter_.DecreaseLevel();
}
