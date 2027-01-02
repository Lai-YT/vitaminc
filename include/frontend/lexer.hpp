#ifndef VITAMINC_INCLUDE_FRONTEND_LEXER_HPP_
#define VITAMINC_INCLUDE_FRONTEND_LEXER_HPP_

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "frontend/location.hpp"

enum class TokenKind : std::uint8_t {
  kIdentifier,
  kNumber,
  kString,

  kKeyword,
  kPunctuator,

  kEOF,
};

struct Token {
  TokenKind kind;
  Location loc;

  /// @note The lexeme behind the token.
  std::string lex;

  /// @note Only meaningful when token is of numbers in range [0, 2^64 - 1].
  std::uint64_t num = 0;
  /// @brief The suffix of the integer constants, if any.
  std::string suffix{};

  /// @note Only meaningful when token is a string literal (decoded contents
  /// without surrounding quotes).
  std::string str{};
};

class Lexer {
 public:
  Lexer(std::string filename, std::string content);

  /// @note Always return the EOF token after EOF is reached.
  Token NextToken();

  std::string_view filename() const  // NOLINT(readability-identifier-naming)
  {
    return filename_;
  }
  std::string_view content() const  // NOLINT(readability-identifier-naming)
  {
    return content_;
  }

 private:
  /// @brief Advance the cursor and the column number of the location by `len`.
  void Advance_(std::size_t len = 1);
  void AdvanceLine_();
  void SkipWhitespaceAndComments_();

  bool StartsWith_(std::string_view prefix) const;

  Token MakeToken_(TokenKind, std::size_t lex_len);
  Token MakeToken_(TokenKind, std::size_t lex_len, std::uint64_t num,
                   std::string suffix = "");
  Token MakeToken_(TokenKind, std::size_t lex_len, std::string str);

  std::string filename_;
  std::string content_;
  std::size_t cursor_ = 0;
  Location loc_ = {1, 1};
};

#endif  // VITAMINC_INCLUDE_FRONTEND_LEXER_HPP_
