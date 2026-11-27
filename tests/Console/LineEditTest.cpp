#include "LineEdit.h"

#include <gtest/gtest.h>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

class LineEditorTest : public ::testing::Test {
   protected:
    void SetUp() override {
        old_cout_ = std::cout.rdbuf(out_.rdbuf());
    }

    void TearDown() override {
        std::cout.rdbuf(old_cout_);
    }

    std::string TakeOutput() {
        std::string s = out_.str();
        out_.str("");
        out_.clear();
        return s;
    }

    LineEditor editor;
    std::ostringstream out_;
    std::streambuf* old_cout_ = nullptr;
};

TEST_F(LineEditorTest, InitResetsContentAndCursor) {
    editor.Init(0);
    editor.AddChar('a');
    editor.Init(1);

    EXPECT_EQ(editor.GetContent(), "");
    EXPECT_EQ(editor.GetCursorPos(), 0U);
}

TEST_F(LineEditorTest, AddCharAppendsAndInsertsInMiddle) {
    editor.Init(0);
    editor.AddChar('a');
    editor.AddChar('c');
    EXPECT_EQ(editor.GetContent(), "ac");
    EXPECT_EQ(editor.GetCursorPos(), 2U);

    editor.MoveLeft();
    editor.AddChar('b');
    EXPECT_EQ(editor.GetContent(), "abc");
    EXPECT_EQ(editor.GetCursorPos(), 2U);
}

TEST_F(LineEditorTest, MoveRespectsBoundaries) {
    editor.Init(0);
    editor.MoveLeft();
    EXPECT_EQ(editor.GetCursorPos(), 0U);

    editor.AddChar('x');
    editor.AddChar('y');
    editor.MoveRight();
    EXPECT_EQ(editor.GetCursorPos(), 2U);

    editor.MoveLeft();
    EXPECT_EQ(editor.GetCursorPos(), 1U);
    editor.MoveRight();
    EXPECT_EQ(editor.GetCursorPos(), 2U);
}

TEST_F(LineEditorTest, ToBeginAndToEnd) {
    editor.Init(0);
    for (char c : std::string("hello")) {
        editor.AddChar(c);
    }

    editor.ToBegin();
    EXPECT_EQ(editor.GetCursorPos(), 0U);

    editor.ToEnd();
    EXPECT_EQ(editor.GetCursorPos(), 5U);
}

TEST_F(LineEditorTest, DeleteCharWorksAndIgnoresAtStart) {
    editor.Init(0);
    editor.DeleteChar();
    EXPECT_EQ(editor.GetContent(), "");
    EXPECT_EQ(editor.GetCursorPos(), 0U);

    editor.AddChar('a');
    editor.AddChar('b');
    editor.AddChar('c');

    editor.DeleteChar();
    EXPECT_EQ(editor.GetContent(), "ab");
    EXPECT_EQ(editor.GetCursorPos(), 2U);

    editor.MoveLeft();
    editor.DeleteChar();
    EXPECT_EQ(editor.GetContent(), "b");
    EXPECT_EQ(editor.GetCursorPos(), 0U);
}

TEST_F(LineEditorTest, DeleteWordFromEndAndMiddle) {
    editor.Init(0);
    for (char c : std::string("hello world")) {
        editor.AddChar(c);
    }

    editor.DeleteWord();
    EXPECT_EQ(editor.GetContent(), "hello ");
    EXPECT_EQ(editor.GetCursorPos(), 6U);

    editor.SetContent("foo bar baz");
    editor.SetCursorPos(7);  // сразу после "bar"
    editor.DeleteWord();
    EXPECT_EQ(editor.GetContent(), "foo  baz");
    EXPECT_EQ(editor.GetCursorPos(), 4U);
}

TEST_F(LineEditorTest, SetContentAndSetCursorPos) {
    editor.Init(0);
    for (char c : std::string("abcdef")) {
        editor.AddChar(c);
    }

    editor.SetContent("xy");
    EXPECT_EQ(editor.GetContent(), "xy");
    EXPECT_EQ(editor.GetCursorPos(), 0U);

    editor.SetCursorPos(1);
    EXPECT_EQ(editor.GetCursorPos(), 1U);
}

TEST_F(LineEditorTest, ShowLinePrintsPromptAndContent) {
    editor.Init(0);
    editor.AddChar('l');
    editor.AddChar('s');
    TakeOutput();

    editor.ShowLine();
    std::string out = TakeOutput();

    EXPECT_NE(out.find("[0]"), std::string::npos);
    EXPECT_NE(out.find("\x1b[32m"), std::string::npos);  // GREEN при code == 0
    EXPECT_NE(out.find("ls"), std::string::npos);
    EXPECT_EQ(out.find("\033[0D"), std::string::npos);   // нет сдвига на 0 влево
}

TEST_F(LineEditorTest, ShowLineRestoresCursorWhenInMiddle) {
    editor.Init(0);
    editor.AddChar('a');
    editor.AddChar('b');
    editor.AddChar('c');
    editor.MoveLeft();
    TakeOutput();

    editor.ShowLine();
    std::string out = TakeOutput();

    // Курсор должен вернуться на 1 символ влево от конца строки
    EXPECT_NE(out.find("\033[1D"), std::string::npos);
}

TEST_F(LineEditorTest, ShowHintsPrintsListAndErrorCodeColor) {
    editor.Init(1);
    editor.AddChar('c');
    TakeOutput();

    editor.ShowHints({"cat", "cp"});
    std::string out = TakeOutput();

    EXPECT_NE(out.find("\x1b[31m"), std::string::npos);  // RED при code != 0
    EXPECT_NE(out.find("[1]"), std::string::npos);
    EXPECT_NE(out.find("cat"), std::string::npos);
    EXPECT_NE(out.find("cp"), std::string::npos);
    EXPECT_NE(out.find("c"), std::string::npos);
}
