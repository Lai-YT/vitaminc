#include "frontend/lexer.hpp"

#include <strings.h>

#include <algorithm>
#include <array>
#include <cassert>
#include <cctype>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include "frontend/error.hpp"
#include "frontend/location.hpp"

Lexer::Lexer(std::string filename, std::string content)
    : filename_{std::move(filename)}, content_{std::move(content)} {
  // Ensure all lines are ended with '\n'.
  if (content_.empty() || content_.back() != '\n') {
    content_.push_back('\n');
  }
}

namespace {

char EscapeChar(char c) {
  switch (c) {
    case 'a':
      return '\a';
    case 'b':
      return '\b';
    case 'f':
      return '\f';
    case 'n':
      return '\n';
    case 'r':
      return '\r';
    case 't':
      return '\t';
    case 'v':
      return '\v';
    // For octal escape sequence, only support the null character.
    case '0':
      return 0;
    default:
      return c;
  }
}

}  // namespace

Token Lexer::NextToken() {
  SkipWhitespaceAndComments_();

  if (cursor_ == content_.size()) {
    return MakeToken_(TokenKind::kEOF, 0);
  }
  assert(cursor_ < content_.size());

  // Keyword.
  static constexpr auto kKeywords = std::array{
      "break",    "continue", "switch", "case", "default", "else",
      "for",      "do",       "if",     "int",  "long",    "short",
      "char",     "unsigned", "signed", "void", "return",  "while",
      "goto",     "struct",   "union",  "enum", "sizeof",  "auto",
      "register", "static",   "extern",
  };
  for (const auto* kw : kKeywords) {
    auto len = std::strlen(kw);
    if (StartsWith_(kw) &&
        !std::isalnum(static_cast<unsigned char>(content_[cursor_ + len])) &&
        content_[cursor_ + len] != '_') {
      auto tok = MakeToken_(TokenKind::kKeyword, len);
      Advance_(len);
      return tok;
    }
  }

  // Multi-letter punctuator.
  static auto punctuators = std::array{
      "->", "...", "||", "&&", "<<", ">>", "--", "++", "==", "!=", "<=", ">=",
  };
  for (auto& punc : punctuators) {
    auto len = std::strlen(punc);
    if (StartsWith_(punc)) {
      auto tok = MakeToken_(TokenKind::kPunctuator, len);
      Advance_(len);
      return tok;
    }
  }

  // Single-letter punctuator.
  if (std::string_view{";:,.-+*/%&!?^|~=<>(){}[]"}.find(content_[cursor_]) !=
      std::string_view::npos) {
    auto tok = MakeToken_(TokenKind::kPunctuator, 1);
    Advance_();
    return tok;
  }

  // Identifier.
  if (std::isalpha(static_cast<unsigned char>(content_[cursor_])) ||
      content_[cursor_] == '_') {
    int len = 0;
    while (std::isalnum(static_cast<unsigned char>(content_[cursor_ + len])) ||
           content_[cursor_ + len] == '_') {
      ++len;
    }

    auto tok = MakeToken_(TokenKind::kIdentifier, len);
    Advance_(len);
    return tok;
  }

  // Integer literal.
  if (std::isdigit(static_cast<unsigned char>(content_[cursor_]))) {
    std::size_t len = 0;
    while (std::isdigit(static_cast<unsigned char>(content_[cursor_ + len]))) {
      ++len;
    }

    std::uint64_t num = 0;
    auto [ptr, ec] = std::from_chars(
        std::next(content_.data(), static_cast<long>(cursor_)),
        std::next(content_.data(), static_cast<long>(cursor_ + len)), num);
    if (ec == std::errc::result_out_of_range) {
      ErrorAt(filename_, content_, loc_, "integer literal out of range");
    }

    std::size_t suf_len = 0;
    while (std::isalpha(
               static_cast<unsigned char>(content_[cursor_ + len + suf_len])) ||
           content_[cursor_ + len + suf_len] == '_') {
      ++suf_len;
    }

    static constexpr auto kIntegerSuffixes =
        std::array{"ull", "llu", "ll", "ul", "lu", "ll", "l", "u"};
    auto suffix = std::string{};
    for (const char* s : kIntegerSuffixes) {
      if (std::strlen(s) == suf_len &&
          strncasecmp(
              std::next(content_.data(), static_cast<long>(cursor_ + len)), s,
              suf_len) == 0) {
        suffix = content_.substr(cursor_ + len, suf_len);
        break;
      }
    }

    // For the long long suffix, the two `l`s should have the same case.
    for (std::size_t i = 1; i < suffix.size(); ++i) {
      const char prev = suffix[i - 1];
      const char curr = suffix[i];
      if ((prev == 'l' || prev == 'L') && (curr == 'l' || curr == 'L') &&
          prev != curr) {
        suffix.clear();
        break;
      }
    }

    if (suffix.empty() && suf_len != 0) {
      Advance_(len);
      ErrorAt(filename_, content_, loc_,
              "invalid suffix '{}' on integer constant",
              content_.substr(cursor_, suf_len));
    }

    auto tok =
        MakeToken_(TokenKind::kNumber, len + suf_len, num, std::move(suffix));
    Advance_(len + suf_len);
    return tok;
  }

  // String literal.
  if (content_[cursor_] == '"') {
    auto len = 0;
    ++len;  // skip opening '"'

    auto str = std::string{};
    while (cursor_ + len < content_.size() && content_[cursor_ + len] != '"' &&
           content_[cursor_ + len] != '\n') {
      if (content_[cursor_ + len] == '\\') {
        ++len;
        str += EscapeChar(content_[cursor_ + len]);
      } else {
        str += content_[cursor_ + len];
      }
      ++len;
    }

    if (cursor_ + len >= content_.size() || content_[cursor_ + len] == '\n') {
      ErrorAt(filename_, content_, loc_, "unterminated string literal");
    }
    ++len;  // skip closing '"'

    auto tok = MakeToken_(TokenKind::kString, len, std::move(str));
    Advance_(len);
    return tok;
  }

  // Character literal.
  if (content_[cursor_] == '\'') {
    auto len = 0;
    ++len;  // skip opening '''

    if (content_[cursor_ + len] == '\n') {
      ErrorAt(filename_, content_, loc_, "unterminated character literal");
    }

    char c = 0;
    if (content_[cursor_ + len] == '\\') {
      ++len;
      c = EscapeChar(content_[cursor_ + len]);
    } else {
      c = content_[cursor_ + len];
    }
    ++len;

    if (content_[cursor_ + len] != '\'') {
      ErrorAt(filename_, content_, loc_, "character literal too long");
    }
    ++len;  // skip closing '''

    auto tok = MakeToken_(TokenKind::kNumber, len, c);
    Advance_(len);
    return tok;
  }

  ErrorAt(filename_, content_, loc_, "invalid token");
}

void Lexer::SkipWhitespaceAndComments_() {
  while (cursor_ < content_.size()) {
    if (std::isspace(static_cast<unsigned char>(content_[cursor_]))) {
      if (content_[cursor_] == '\n') {
        AdvanceLine_();
      } else {
        Advance_();
      }
      continue;
    }

    // Skip line comments.
    if (StartsWith_("//")) {
      Advance_(2);
      while (content_[cursor_] != '\n') {
        Advance_();
      }
      continue;
    }

    // Skip block comments.
    if (StartsWith_("/*")) {
      auto end = content_.find("*/", cursor_ + 2);
      if (end == std::string::npos) {
        ErrorAt(filename_, content_, loc_, "unterminated /* comment");
      }
      end += 2;  // step over "*/"
      // Update the line number by counting newlines between `cursor_` and
      // `end`, and the column number by counting characters after the last
      // newline.
      auto nline = std::count(content_.begin() + static_cast<long>(cursor_),
                              content_.begin() + static_cast<long>(end), '\n');
      loc_.line += static_cast<int>(nline);
      if (nline > 0) {
        auto newline = content_.find_last_of('\n', end - 1);
        loc_.column = static_cast<int>(end - newline);
      } else {
        loc_.column += static_cast<int>(end - cursor_);
      }
      cursor_ = end;
      continue;
    }

    break;
  }
}

Token Lexer::MakeToken_(TokenKind kind, std::size_t lex_len) {
  return Token{kind, loc_, content_.substr(cursor_, lex_len)};
}

Token Lexer::MakeToken_(TokenKind kind, std::size_t lex_len, std::uint64_t num,
                        std::string suffix) {
  return Token{kind, loc_, content_.substr(cursor_, lex_len), num,
               std::move(suffix)};
}

Token Lexer::MakeToken_(TokenKind kind, std::size_t lex_len, std::string str) {
  return Token{kind, loc_, content_.substr(cursor_, lex_len),
               0,    "",   std::move(str)};
}

void Lexer::Advance_(std::size_t len) {
  cursor_ += len;
  loc_.column += static_cast<int>(len);
}

void Lexer::AdvanceLine_() {
  ++cursor_;
  ++loc_.line;
  loc_.column = 1;
}

bool Lexer::StartsWith_(std::string_view prefix) const {
  return cursor_ + prefix.size() <= content_.size() &&
         content_.compare(cursor_, prefix.size(), prefix) == 0;
}
