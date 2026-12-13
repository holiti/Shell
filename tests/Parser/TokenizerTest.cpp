#include "Tokenizer.h"

#include <gtest/gtest.h>

using Type = Tokenizer::TokenType;

TEST(Tokenizer, EmptyInputAndRepeatedEnd) {
    EXPECT_EQ(Tokenizer("").GetType(), Type::End);

    Tokenizer t("    ");
    EXPECT_EQ(t.GetType(), Type::End);
    t.Consume();
    EXPECT_EQ(t.GetType(), Type::End);
}

TEST(Tokenizer, ExtraSpaces) {
    Tokenizer t("  echo   hello  ");
    ASSERT_EQ(t.GetType(), Type::Word);
    EXPECT_EQ(t.GetValue(), "echo");
    t.Consume();
    ASSERT_EQ(t.GetType(), Type::Word);
    EXPECT_EQ(t.GetValue(), "hello");
    t.Consume();
    EXPECT_EQ(t.GetType(), Type::End);
}

TEST(Tokenizer, AdjacentOperators) {
    Tokenizer t("&&&|||()<<<>>>");
    for (Type type :
         {Type::And, Type::Ampersand, Type::Or, Type::Pipe, Type::LParen, Type::RParen,
          Type::HereDoc, Type::Input, Type::Append, Type::Output}) {
        ASSERT_EQ(t.GetType(), type);
        t.Consume();
    }
    EXPECT_EQ(t.GetType(), Type::End);
}

TEST(Tokenizer, OperatorsBetweenWords) {
    Tokenizer t("cat<in|sort>>out");
    EXPECT_EQ(t.GetValue(), "cat");
    t.Consume();
    EXPECT_EQ(t.GetType(), Type::Input);
    t.Consume();
    EXPECT_EQ(t.GetValue(), "in");
    t.Consume();
    EXPECT_EQ(t.GetType(), Type::Pipe);
    t.Consume();
    EXPECT_EQ(t.GetValue(), "sort");
    t.Consume();
    EXPECT_EQ(t.GetType(), Type::Append);
    t.Consume();
    EXPECT_EQ(t.GetValue(), "out");
    t.Consume();
    EXPECT_EQ(t.GetType(), Type::End);
}

TEST(Tokenizer, EmptyQuotesAreWords) {
    Tokenizer t(R"('' "")");
    for (int i = 0; i < 2; ++i) {
        ASSERT_EQ(t.GetType(), Type::Word);
        EXPECT_TRUE(t.GetValue().empty());
        t.Consume();
    }
    EXPECT_EQ(t.GetType(), Type::End);
}

TEST(Tokenizer, JoinedQuotedAndUnquotedParts) {
    Tokenizer t(R"(ab" c|d"'&&'ef)");
    ASSERT_EQ(t.GetType(), Type::Word);
    EXPECT_EQ(t.GetValue(), "ab c|d&&ef");
    t.Consume();
    EXPECT_EQ(t.GetType(), Type::End);
}

TEST(Tokenizer, EscapedCharacters) {
    Tokenizer t(R"(a\ b\|c\&d)");
    EXPECT_EQ(t.GetValue(), "a b|c&d");
    t.Consume();
    EXPECT_EQ(t.GetType(), Type::End);
}

TEST(Tokenizer, InvalidFirstWord) {
    EXPECT_THROW(Tokenizer("'abc"), TokenizerError);
    EXPECT_THROW(Tokenizer("\"abc"), TokenizerError);
    EXPECT_THROW(Tokenizer("abc\\"), TokenizerError);
}

TEST(Tokenizer, UnclosedQuotePosition) {
    Tokenizer t("echo ab'cd");
    try {
        t.Consume();
        FAIL() << "Expected TokenizerError";
    } catch (const TokenizerError& e) {
        EXPECT_EQ(e.GetPos(), 7u);
    }
}

TEST(Tokenizer, TrailingBackslashPosition) {
    Tokenizer t("echo ab\\");
    try {
        t.Consume();
        FAIL() << "Expected TokenizerError";
    } catch (const TokenizerError& e) {
        EXPECT_EQ(e.GetPos(), 7u);
    }
}

// These cases assume Bash quoting and whitespace rules.
TEST(ShellRules, TabSeparatesWords) {
    Tokenizer t("echo\thello");
    EXPECT_EQ(t.GetValue(), "echo");
    t.Consume();
    ASSERT_EQ(t.GetType(), Type::Word);
    EXPECT_EQ(t.GetValue(), "hello");
}

TEST(ShellRules, SingleQuotesKeepBackslash) {
    Tokenizer t(R"('a\b')");
    EXPECT_EQ(t.GetValue(), R"(a\b)");
}

TEST(ShellRules, SingleQuotedPathEndingInBackslash) {
    Tokenizer t(R"('dir\')");
    EXPECT_EQ(t.GetValue(), "dir\\");
}

TEST(ShellRules, DoubleQuotesKeepBackslashBeforeLetter) {
    Tokenizer t(R"("a\q")");
    EXPECT_EQ(t.GetValue(), R"(a\q)");
}
