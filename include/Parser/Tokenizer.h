

#ifndef TOKENIZER
#define TOKENIZER

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

/// @brief Tokenization error with a position in the input string.
class TokenizerError : public std::runtime_error {
   public:
    TokenizerError(const std::string& message, size_t pos)
        : std::runtime_error(message), pos_(pos) {
    }

    /// @return Zero-based byte offset of the error.
    size_t GetPos() const noexcept {
        return pos_;
    }

   private:
    size_t pos_;
};

/// @brief Reads one token at a time from a command line.
class Tokenizer {
   public:
    enum class TokenType : uint8_t {
        Word,

        Ampersand,  // &
        Semicolon,  // ;
        And,        // &&
        Or,         // ||
        Pipe,       // |
        LParen,     // (
        RParen,     // )

        Input,      // <
        Output,     // >
        Append,     // >>
        HereDoc,    // <<

        End,
        Error,
        Null,
    };

    struct Token {
        std::string str_ = "";
        TokenType type_ = TokenType::Null;
    };

    /// Reads the first token.
    /// @throws TokenizerError If the first token is malformed.
    explicit Tokenizer(std::string);

    /// Advances to the next token. Does nothing after End or Error.
    /// @throws TokenizerError On an unclosed quote or a trailing escape character.
    void Consume();

    /// Retrurn the TokenType of current entity
    [[nodiscard]] TokenType GetType() const;
    /// Returns the operator or word after quote removal and escape processing.
    /// The view is valid until the next Consume() call or object destruction.
    [[nodiscard]] std::string_view GetValue() const;

   private:
    [[nodiscard]] bool IsOperator() const;
    void ReadOperator();
    void ReadWord();

    /// Return true if ch is separator (' ', '\t')
    [[nodiscard]] static bool IsSepartor(char ch);

    std::string in_ = "";
    size_t pos_ = 0;
    Token token_;

    static const std::unordered_map<std::string_view, TokenType> operators;
};

#endif
