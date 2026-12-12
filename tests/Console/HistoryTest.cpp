#include "History.h"
#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>

namespace {
namespace fs = std::filesystem;

class HistoryTest : public ::testing::Test {
protected:
    fs::path dir;
    std::string path;

    void SetUp() override {
        auto pattern = (fs::temp_directory_path() / "history-XXXXXX").string();
        ASSERT_NE(::mkdtemp(pattern.data()), nullptr);
        dir = pattern;
        path = (dir / "ShellLog").string();
    }

    void TearDown() override {
        std::error_code ec;
        if (!dir.empty()) fs::remove_all(dir, ec);
    }

    void Seed(const std::string& text) {
        std::ofstream out(path);
        out << text;
        if (!out) throw std::runtime_error("Cannot seed history");
    }

    std::string Read() const {
        std::ifstream in(path);
        if (!in) throw std::runtime_error("Cannot read history");
        return {std::istreambuf_iterator<char>(in), {}};
    }
};

TEST_F(HistoryTest, EmptyAndFirstWrite) {
    HistoryLog log(path);
    EXPECT_TRUE(fs::exists(path));
    EXPECT_EQ(log.GetSize(), 0u);
    EXPECT_TRUE(log.GetLine(0).empty());
    log.AddLine("");
    EXPECT_EQ(log.GetSize(), 0u);
    log.AddLine("ls");
    log.AddLine("");
    EXPECT_EQ(log.GetSize(), 1u);
    EXPECT_EQ(log.GetLine(0), "ls");
    EXPECT_EQ(Read(), "ls\n");
}

TEST_F(HistoryTest, ReverseOrderAndBounds) {
    Seed("ls\npwd\necho hello\n");
    HistoryLog log(path);
    EXPECT_EQ(log.GetSize(), 3u);
    EXPECT_EQ(log.GetLine(0), "echo hello");
    EXPECT_EQ(log.GetLine(1), "pwd");
    EXPECT_EQ(log.GetLine(2), "ls");
    EXPECT_TRUE(log.GetLine(3).empty());
    EXPECT_TRUE(log.GetLine(std::numeric_limits<size_t>::max()).empty());
}

TEST_F(HistoryTest, AppendAndReopen) {
    {
        HistoryLog log(path);
        log.AddLine("ls");
        log.AddLine("  echo\t hello  ");
        log.AddLine(std::string(10000, 'x'));
        EXPECT_EQ(log.GetSize(), 3u);
    }
    HistoryLog log(path);
    EXPECT_EQ(log.GetSize(), 3u);
    EXPECT_EQ(log.GetLine(0), std::string(10000, 'x'));
    EXPECT_EQ(log.GetLine(1), "  echo\t hello  ");
    EXPECT_EQ(log.GetLine(2), "ls");
}

TEST_F(HistoryTest, AppendAfterReadingLastLine) {
    Seed("ls\npwd");
    HistoryLog log(path);
    ASSERT_EQ(log.GetLine(0), "pwd");
    log.AddLine("date");
    EXPECT_EQ(Read(), "ls\npwd\ndate\n");
    EXPECT_EQ(log.GetSize(), 3u);
    EXPECT_EQ(log.GetLine(0), "date");
}

TEST_F(HistoryTest, AppendAfterReadingOlderLine) {
    Seed("ls\npwd\n");
    HistoryLog log(path);
    ASSERT_EQ(log.GetLine(1), "ls");
    log.AddLine("date");
    EXPECT_EQ(Read(), "ls\npwd\ndate\n");
    EXPECT_EQ(log.GetLine(0), "date");
}

TEST_F(HistoryTest, RepeatedReadAfterEOF) {
    Seed("ls\npwd");
    HistoryLog log(path);
    for (int i = 0; i < 3; ++i) {
        EXPECT_EQ(log.GetLine(0), "pwd");
        EXPECT_EQ(log.GetLine(1), "ls");
    }
}

TEST_F(HistoryTest, FailedWriteDoesNotAddIndex) {
    try {
        HistoryLog log((dir / "missing" / "ShellLog").string());
        try { log.AddLine("ls"); }
        catch (const std::runtime_error&) {}
        EXPECT_EQ(log.GetSize(), 0u);
    } catch (const std::runtime_error&) {} // Rejecting an invalid path is OK.
}

TEST_F(HistoryTest, NavigationAndDraft) {
    Seed("ls\npwd");
    History history(path);
    std::string draft = "draft";
    history.SaveCmd(draft);
    draft[0] = 'X';
    EXPECT_EQ(history.PrevCmd(), "pwd");
    EXPECT_EQ(history.PrevCmd(), "ls");
    EXPECT_EQ(history.NextCmd(), "pwd");
    EXPECT_EQ(history.NextCmd(), "draft");
    (void)history.NextCmd();
    EXPECT_EQ(history.PrevCmd(), "pwd");
    history.Init();
    EXPECT_EQ(history.NextCmd(), "");
    EXPECT_EQ(history.PrevCmd(), "pwd");
    EXPECT_EQ(history.NextCmd(), "");
}

TEST_F(HistoryTest, OldestBoundaryThenNext) {
    Seed("ls\npwd");
    History history(path);
    history.SaveCmd("draft");
    ASSERT_EQ(history.PrevCmd(), "pwd");
    ASSERT_EQ(history.PrevCmd(), "ls");
    for (int i = 0; i < 3; ++i) (void)history.PrevCmd();
    EXPECT_EQ(history.NextCmd(), "pwd");
    EXPECT_EQ(history.NextCmd(), "draft");
}

TEST_F(HistoryTest, EmptyHistoryThenWrite) {
    History history(path);
    EXPECT_TRUE(history.PrevCmd().empty());
    EXPECT_TRUE(history.PrevCmd().empty());
    history.WriteCmd("ls");
    EXPECT_EQ(history.PrevCmd(), "ls");
}

TEST_F(HistoryTest, RecallExecuteAndSave) {
    Seed("ls\npwd");
    {
        History history(path);
        auto cmd = history.PrevCmd();
        ASSERT_EQ(cmd, "pwd");
        history.WriteCmd(cmd);
    }
    History history(path);
    EXPECT_EQ(Read(), "ls\npwd\npwd\n");
    EXPECT_EQ(history.PrevCmd(), "pwd");
    EXPECT_EQ(history.PrevCmd(), "pwd");
    EXPECT_EQ(history.PrevCmd(), "ls");
}

} // namespace
