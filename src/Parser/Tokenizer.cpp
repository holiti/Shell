

#include "Tokenizer.h"

#include <spdlog/spdlog.h>
#include <unordered_map>

using TokenType = Tokenizer::TokenType;

const std::unordered_map<std::string_view, TokenType> Tokenizer::operators = {
  {"&", TokenType::Ampersand}, {"&&", TokenType::And},     {"||", TokenType::Or},
  {"|", TokenType::Pipe},      {"(", TokenType::LParen},   {")", TokenType::RParen},
  {"<", TokenType::Input},     {">", TokenType::Output},   {">>", TokenType::Append},
  {"<<", TokenType::HereDoc},  {";", TokenType::Semicolon}};

Tokenizer::Tokenizer(std::string str) : in_(str) {
    Consume();
}

TokenType Tokenizer::GetType() const {
    return token_.type_;
}

std::string_view Tokenizer::GetValue() const {
    return token_.str_;
}

void Tokenizer::Consume() {
    while (pos_ < in_.size() && IsSepartor(in_[pos_])) {
        ++pos_;
    }

    if (pos_ >= in_.size()) {
        token_.str_.clear();
        token_.type_ = TokenType::End;
        return;
    }

    if (IsOperator()) {
        ReadOperator();
    } else {
        ReadWord();
    }
}

bool Tokenizer::IsOperator() const {
    std::string_view str(in_);

    if (pos_ + 1 < str.size() && operators.contains(str.substr(pos_, 2))) {
        return true;
    } else if (operators.contains(str.substr(pos_, 1))) {
        return true;
    }
    return false;
}

void Tokenizer::ReadOperator() {
    std::string_view str(in_);

    if (pos_ + 1 < str.size() && operators.contains(str.substr(pos_, 2))) {
        token_.type_ = operators.at(str.substr(pos_, 2));
        pos_ += 2;
    } else if (operators.contains(str.substr(pos_, 1))) {
        token_.type_ = operators.at(str.substr(pos_, 1));
        pos_ += 1;
    } else {
        spdlog::warn("Tokenizer: unknown operator at byte {}", pos_);
        throw TokenizerError("Unknown operator", pos_);
    }
}

void Tokenizer::ReadWord() {
    enum class Quot : uint8_t {
        Ordinary,
        Double,
        Null,
    };

    Quot quot = Quot::Null;
    size_t quote_pos = 0;
    token_.str_.clear();

    while (pos_ < in_.size() && !((IsSepartor(in_[pos_]) || IsOperator()) && quot == Quot::Null)) {
        if (in_[pos_] == '"' && quot != Quot::Ordinary) {
            quot = (quot == Quot::Double ? Quot::Null : Quot::Double);
            quote_pos = pos_;
            ++pos_;
            continue;
        } else if (in_[pos_] == '\'' && quot != Quot::Double) {
            quot = (quot == Quot::Ordinary ? Quot::Null : Quot::Ordinary);
            quote_pos = pos_;
            ++pos_;
            continue;
        }

        if (in_[pos_] == '\\' && quot == Quot::Null) {
            ++pos_;
            if (pos_ == in_.size()) {
                spdlog::warn("Tokenizer: trailing backslash at byte {}", pos_ - 1);
                throw TokenizerError("Trailing backslash", pos_ - 1);
            }
        }
        token_.str_.push_back(in_[pos_]);
        ++pos_;
    }

    if (quot != Quot::Null) {
        spdlog::warn("Tokenizer: unclosed quote at byte {}", quote_pos);
        throw TokenizerError(
            quot == Quot::Double ? "Unclosed double quote" : "Unclosed single quote", quote_pos);
    }
    token_.type_ = TokenType::Word;
}

bool Tokenizer::IsSepartor(char ch) {
    return ch == '\t' || ch == ' ';
}
