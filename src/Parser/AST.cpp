#include "AST.h"

#include "Tokenizer.h"
#include "spdlog/spdlog.h"

#include <gtest/gtest.h>
#include <memory>
#include <optional>

template <typename T>
static void TryRedirection(T& obj, Redirection&& rd) {
    using Kind = Redirection::Kind;
    if (rd.dir_ == Kind::kInput || rd.dir_ == Kind::kHereDoc) {
        if (obj.in_ != std::nullopt) {
            throw ParserError("Obj: Input already given");
        }
        obj.in_ = std::move(rd);
    } else {
        if (obj.out_ != std::nullopt) {
            throw ParserError("Obj: Output already given");
        }
        obj.out_ = std::move(rd);
    }
}

Parser::Parser(Tokenizer&& tk) : tk_(tk) {
}

List Parser::MakeAst() {
    List list = ParseList();
    if (tk_.GetType() != Tokenizer::TokenType::End) {
        spdlog::error("Parser: End not achieved");
        throw ParserError("End not achieved");
    }
    return list;
}

List Parser::ParseList() {
    List list;
    Tokenizer::TokenType type = Tokenizer::TokenType::Null;
    do {
        type = tk_.GetType();

        if (type == Tokenizer::TokenType::End || type == Tokenizer::TokenType::RParen) {
            break;
        }

        list.list_.push_back(ParseAndOr());

        type = tk_.GetType();

        if (type == Tokenizer::TokenType::Ampersand) {
            list.list_.back().is_bg_process_ = true;
            tk_.Consume();
        } else if (type == Tokenizer::TokenType::Semicolon) {
            tk_.Consume();
        }
    } while (type == Tokenizer::TokenType::Ampersand || type == Tokenizer::TokenType::Semicolon);

    type = tk_.GetType();
    if (type != Tokenizer::TokenType::End && type != Tokenizer::TokenType::RParen) {
        spdlog::warn("Parser: unexpected token in list");
        throw ParserError("List: Unexpected token");
    }

    spdlog::debug("Parser: parsed {} chains", list.list_.size());

    return list;
}

AndOr Parser::ParseAndOr() {
    using Token = Tokenizer::TokenType;
    using Sep = AndOr::Separator;
    AndOr list;
    Token type = Token::Null;
    Sep last_sep = Sep::kNull;

    do {
        list.list_.emplace_back(last_sep, ParsePipeline());

        type = tk_.GetType();
        if (type == Token::And) {
            last_sep = AndOr::Separator::kAnd;
            tk_.Consume();
        } else if (type == Token::Or) {
            last_sep = AndOr::Separator::kOr;
            tk_.Consume();
        } else {
            last_sep = Sep::kNull;
        }

    } while (type == Token::And || type == Token::Or);

    spdlog::debug("Parser: parsed AndOr with {} pipelines", list.list_.size());

    return list;
}

Pipeline Parser::ParsePipeline() {
    using Token = Tokenizer::TokenType;
    Pipeline pipe;

    while (true) {
        if (tk_.GetType() == Token::LParen) {
            pipe.list_.emplace_back(ParseGroup());
        } else {
            pipe.list_.emplace_back(ParseSimple());
        }

        const bool have_prev = pipe.list_.size() > 1;
        const bool have_next = tk_.GetType() == Token::Pipe;

        auto visitor = [have_prev, have_next](const auto& cmd) {
            if (have_prev && cmd.in_ != std::nullopt) {
                spdlog::warn("Parser: conflicting pipeline input");
                throw ParserError("Pipeline: input already redirected");
            }

            if (have_next && cmd.out_ != std::nullopt) {
                spdlog::warn("Parser: conflicting pipeline output");
                throw ParserError("Pipeline: output already redirected");
            }
        };

        std::visit(visitor, pipe.list_.back());

        if (!have_next) {
            break;
        }

        tk_.Consume();
    }

    spdlog::debug("Parser: parsed pipeline with {} commands", pipe.list_.size());

    return pipe;
}

Group Parser::ParseGroup() {
    using Token = Tokenizer::TokenType;
    Group group;

    if (tk_.GetType() != Token::LParen) {
        throw ParserError("Group: absent left parenthesis");
    }
    tk_.Consume();

    group.list_ = std::make_unique<List>(ParseList());

    if (group.list_->list_.empty()) {
        throw ParserError("Group: empty group");
    }

    if (tk_.GetType() != Token::RParen) {
        throw ParserError("Group: absent right parenthesis");
    }
    tk_.Consume();

    while (true) {
        const auto type = tk_.GetType();
        if (!IsRedirection(type)) {
            break;
        }

        TryRedirection(group, ParseRedirection());
    }

    spdlog::debug("Parser: parsed group with {} chains", group.list_->list_.size());

    return group;
}

Simple Parser::ParseSimple() {
    using Token = Tokenizer::TokenType;
    Simple simple;

    while (true) {
        Token type = tk_.GetType();
        if (type == Token::Word) {
            simple.list_.emplace_back(tk_.GetValue());
            tk_.Consume();
        } else if (IsRedirection(type)) {
            TryRedirection(simple, ParseRedirection());
        } else {
            break;
        }
    }
    if (simple.list_.empty()) {
        throw ParserError("Simple: expected command");
    }

    spdlog::debug("Parser: parsed simple command with {} words", simple.list_.size());
    return simple;
}

Redirection Parser::ParseRedirection() {
    using Token = Tokenizer::TokenType;
    using Kind = Redirection::Kind;

    Redirection rd;

    switch (tk_.GetType()) {
        case Token::Input:
            rd.dir_ = Kind::kInput;
            break;
        case Token::Output:
            rd.dir_ = Kind::kOutput;
            break;
        case Token::Append:
            rd.dir_ = Kind::kAppend;
            break;
        case Token::HereDoc:
            rd.dir_ = Kind::kHereDoc;
            break;
        default:
            throw ParserError("Redirection: unexpected operator");
    }

    tk_.Consume();

    if (tk_.GetType() != Token::Word) {
        throw ParserError("Redirection: expected word after operator");
    }

    rd.name_ = tk_.GetValue();
    tk_.Consume();

    spdlog::debug("Parser: parsed redirection to '{}'", rd.name_);

    return rd;
}

bool Parser::IsRedirection(Tokenizer::TokenType type) {
    using Token = Tokenizer::TokenType;
    return type == Token::Input || type == Token::Output || type == Token::Append ||
           type == Token::HereDoc;
}
