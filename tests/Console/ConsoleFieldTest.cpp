
#include "ConsoleField.h"

#include <cstddef>
#include <filesystem>
#include <gtest/gtest.h>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace {

// Field::ReDraw() asks the terminal for its cursor position with ESC[6n.
// Supply synthetic terminal replies so tests do not require an actual TTY.
class TerminalIoRedirect {
   public:
    explicit TerminalIoRedirect(std::size_t replies = 1024)
        : input_(MakeReplies(replies))
        , old_cin_buffer_(std::cin.rdbuf())
        , old_cout_buffer_(std::cout.rdbuf())
        , old_cin_state_(std::cin.rdstate())
        , old_cout_state_(std::cout.rdstate()) {
        std::cin.clear();
        std::cout.clear();
        std::cin.rdbuf(input_.rdbuf());
        std::cout.rdbuf(output_.rdbuf());
    }

    TerminalIoRedirect(const TerminalIoRedirect&) = delete;
    TerminalIoRedirect& operator=(const TerminalIoRedirect&) = delete;

    ~TerminalIoRedirect() {
        std::cin.rdbuf(old_cin_buffer_);
        std::cout.rdbuf(old_cout_buffer_);
        std::cin.clear(old_cin_state_);
        std::cout.clear(old_cout_state_);
    }

   private:
    static std::string MakeReplies(std::size_t count) {
        std::string replies;
        replies.reserve(count * 6);
        for (std::size_t i = 0; i < count; ++i) {
            replies += "\033[1;1R";
        }
        return replies;
    }

    std::istringstream input_;
    std::ostringstream output_;
    std::streambuf* old_cin_buffer_;
    std::streambuf* old_cout_buffer_;
    std::ios::iostate old_cin_state_;
    std::ios::iostate old_cout_state_;
};

class CommandFieldTest : public ::testing::Test {
   protected:
    // Keep this first: it redirects streams before Field::Init() uses them.
    TerminalIoRedirect terminal_io_;
    CommandField field_;
    std::filesystem::path working_directory_{"."};

    void SetUp() override {
        // UpdateCursor() divides and takes modulo by row_size_.
        field_.SetRowSize(80);
        field_.Init(1, 0, working_directory_);
    }

    void AddText(std::string_view text) {
        for (char ch : text) {
            field_.AddChar(ch);
        }
    }
};

TEST_F(CommandFieldTest, StartsWithEmptyCommand) {
    EXPECT_TRUE(field_.GetString().empty());
}

TEST_F(CommandFieldTest, CursorPositionStartsAtZero) {
    EXPECT_EQ(field_.CursorPosition(), 0U);
}

TEST_F(CommandFieldTest, AddCharAppendsAtCursor) {
    AddText("hello");

    EXPECT_EQ(field_.GetString(), "hello");
    EXPECT_EQ(field_.CursorPosition(), 5U);
}

TEST_F(CommandFieldTest, AddCharInsertsAtCursor) {
    AddText("helo");
    field_.Move(CommandField::MoveSide::kLeft);
    field_.Move(CommandField::MoveSide::kLeft);
    field_.AddChar('l');

    EXPECT_EQ(field_.GetString(), "hello");
    EXPECT_EQ(field_.CursorPosition(), 3U);
}

TEST_F(CommandFieldTest, MoveLeftChangesCursorPosition) {
    AddText("hello");
    field_.Move(CommandField::MoveSide::kLeft);

    EXPECT_EQ(field_.CursorPosition(), 4U);
}

TEST_F(CommandFieldTest, MoveRightChangesCursorPosition) {
    AddText("hello");
    field_.Move(CommandField::MoveSide::kLeft);
    field_.Move(CommandField::MoveSide::kRight);

    EXPECT_EQ(field_.CursorPosition(), 5U);
}

TEST_F(CommandFieldTest, MoveLeftDoesNotCrossPrompt) {
    field_.Move(CommandField::MoveSide::kLeft);

    EXPECT_EQ(field_.CursorPosition(), 0U);
}

TEST_F(CommandFieldTest, MoveRightDoesNotCrossEndOfCommand) {
    AddText("hello");
    field_.Move(CommandField::MoveSide::kRight);

    EXPECT_EQ(field_.CursorPosition(), 5U);
}

TEST_F(CommandFieldTest, DeleteCharRemovesCharacterBeforeCursor) {
    AddText("hello");
    field_.DeleteChar();

    EXPECT_EQ(field_.GetString(), "hell");
    EXPECT_EQ(field_.CursorPosition(), 4U);
}

TEST_F(CommandFieldTest, DeleteCharDoesNothingAtStartOfCommand) {
    AddText("hello");
    field_.ToBegin();
    field_.DeleteChar();

    EXPECT_EQ(field_.GetString(), "hello");
    EXPECT_EQ(field_.CursorPosition(), 0U);
}

TEST_F(CommandFieldTest, ToBeginMovesCursorToStartOfCommand) {
    AddText("world");
    field_.ToBegin();

    EXPECT_EQ(field_.CursorPosition(), 0U);
}

TEST_F(CommandFieldTest, ToEndMovesCursorToEndOfCommand) {
    AddText("hello");
    field_.ToBegin();
    field_.ToEnd();

    EXPECT_EQ(field_.CursorPosition(), 5U);
}

TEST_F(CommandFieldTest, DeleteWordRemovesPreviousWord) {
    AddText("hello world");
    field_.DeleteWord();

    EXPECT_EQ(field_.GetString(), "hello ");
    EXPECT_EQ(field_.CursorPosition(), 6U);
}

TEST_F(CommandFieldTest, DeleteWordAtStartDoesNothing) {
    AddText("hello world");
    field_.ToBegin();
    field_.DeleteWord();

    EXPECT_EQ(field_.GetString(), "hello world");
    EXPECT_EQ(field_.CursorPosition(), 0U);
}

TEST_F(CommandFieldTest, ClearContentRemovesOnlyCommand) {
    AddText("hello world");
    field_.ClearContent();

    EXPECT_TRUE(field_.GetString().empty());
    EXPECT_EQ(field_.CursorPosition(), 0U);
}

TEST_F(CommandFieldTest, CursorPositionTracksInsertionInMiddle) {
    AddText("abcd");
    field_.ToBegin();
    field_.Move(CommandField::MoveSide::kRight);
    field_.Move(CommandField::MoveSide::kRight);
    field_.AddChar('X');

    EXPECT_EQ(field_.GetString(), "abXcd");
    EXPECT_EQ(field_.CursorPosition(), 3U);
}

class HintFieldTest : public ::testing::Test {
   protected:
    TerminalIoRedirect terminal_io_;
    HintField field_;
    std::vector<std::string> hints_{"alpha", "beta", "gamma"};

    void SetUp() override {
        field_.Init(1, hints_);
    }
};

TEST_F(HintFieldTest, SelectReturnsFirstHintInitially) {
    EXPECT_EQ(field_.Select(), "alpha");
}

TEST_F(HintFieldTest, NextSelectsFollowingHint) {
    field_.Next();

    EXPECT_EQ(field_.Select(), "beta");
}

TEST_F(HintFieldTest, BackSelectsPreviousHint) {
    field_.Next();
    field_.Back();

    EXPECT_EQ(field_.Select(), "alpha");
}

TEST_F(HintFieldTest, BackAtFirstHintDoesNothing) {
    field_.Back();

    EXPECT_EQ(field_.Select(), "alpha");
}

TEST_F(HintFieldTest, NextStopsAtLastHint) {
    field_.Next();
    field_.Next();
    field_.Next();

    EXPECT_EQ(field_.Select(), "gamma");
}

}  // namespace
