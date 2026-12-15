#include "AST.h"

#include <gtest/gtest.h>

namespace {

List Parse(const char* input) {
    return Parser{Tokenizer{input}}.MakeAst();
}

TEST(ParserTest, EmptyInput) {
    EXPECT_TRUE(Parse("   ").list_.empty());
}

TEST(ParserTest, RedirectionIsNotAnArgument) {
    const auto tree = Parse("echo 'hello world' >> log.txt done");
    ASSERT_EQ(tree.list_.size(), 1u);
    const auto& pipes = tree.list_.front().list_;
    ASSERT_EQ(pipes.size(), 1u);
    const auto& cmds = pipes.front().second.list_;
    ASSERT_EQ(cmds.size(), 1u);

    const auto& cmd = std::get<Simple>(cmds.front());
    const std::vector<Argument> expected{"echo", "hello world", "done"};

    EXPECT_EQ(cmd.list_, expected);
    EXPECT_FALSE(cmd.in_);
    ASSERT_TRUE(cmd.out_);
    EXPECT_EQ(cmd.out_->dir_, Redirection::Kind::kAppend);
    EXPECT_EQ(cmd.out_->name_, "log.txt");
}

TEST(ParserTest, PipelineBindsBeforeAndOr) {
    const auto tree = Parse("cat file | wc -l && echo ok || echo fail & wait; pwd");
    ASSERT_EQ(tree.list_.size(), 3u);
    EXPECT_TRUE(tree.list_[0].is_bg_process_);
    EXPECT_FALSE(tree.list_[1].is_bg_process_);
    EXPECT_FALSE(tree.list_[2].is_bg_process_);

    const auto& pipes = tree.list_[0].list_;
    ASSERT_EQ(pipes.size(), 3u);
    EXPECT_EQ(pipes[0].second.list_.size(), 2u);
    EXPECT_EQ(pipes[0].first, AndOr::Separator::kNull);
    EXPECT_EQ(pipes[1].first, AndOr::Separator::kAnd);
    EXPECT_EQ(pipes[2].first, AndOr::Separator::kOr);
    EXPECT_EQ(tree.list_[1].list_.at(0).first, AndOr::Separator::kNull);
}

TEST(ParserTest, SeparatorPrecedesPipeline) {
    using Sep = AndOr::Separator;
    const auto tree = Parse("a || b && c");
    const auto& pipes = tree.list_.at(0).list_;
    ASSERT_EQ(pipes.size(), 3u);
    EXPECT_EQ(pipes[0].first, Sep::kNull);
    EXPECT_EQ(pipes[1].first, Sep::kOr);
    EXPECT_EQ(pipes[2].first, Sep::kAnd);
    EXPECT_EQ(std::get<Simple>(pipes[1].second.list_.at(0)).list_.at(0), "b");
    EXPECT_EQ(std::get<Simple>(pipes[2].second.list_.at(0)).list_.at(0), "c");
}

TEST(ParserTest, RejectsMissingPipeline) {
    for (const char* input : {"ls &&", "ls ||", "a && || b", "a || ; b", "(a &&)"}) {
        SCOPED_TRACE(input);
        EXPECT_THROW(Parse(input), ParserError);
    }
}

TEST(ParserTest, OutputBelongsToWholeGroup) {
    const auto tree = Parse("(echo one; echo two) > out");
    const auto& cmds = tree.list_.at(0).list_.at(0).second.list_;
    const auto& group = std::get<Group>(cmds.at(0));
    ASSERT_TRUE(group.list_);
    EXPECT_EQ(group.list_->list_.size(), 2u);
    ASSERT_TRUE(group.out_);
    EXPECT_EQ(group.out_->dir_, Redirection::Kind::kOutput);
    EXPECT_EQ(group.out_->name_, "out");
}

TEST(ParserTest, RejectsInvalidSyntax) {
    for (const char* input : {"()", "(echo", "echo)", "echo |", "|| ls", "cat >"}) {
        SCOPED_TRACE(input);
        EXPECT_THROW(Parse(input), ParserError);
    }
}

TEST(ParserTest, RejectsConflictingRedirections) {
    EXPECT_THROW(Parse("cat < a < b"), ParserError);
    EXPECT_THROW(Parse("echo > a >> b"), ParserError);
    EXPECT_THROW(Parse("echo > out | wc"), ParserError);
}

TEST(ParserTest, FirstCommandAcceptsInput) {
    const auto tree = Parse("cat < in | wc");
    const auto& cmds = tree.list_.at(0).list_.at(0).second.list_;
    ASSERT_EQ(cmds.size(), 2u);
    const auto& cat = std::get<Simple>(cmds[0]);
    ASSERT_TRUE(cat.in_);
    EXPECT_EQ(cat.in_->dir_, Redirection::Kind::kInput);
    EXPECT_EQ(cat.in_->name_, "in");
}

TEST(ParserTest, StandaloneCommandAcceptsHereDoc) {
    const auto tree = Parse("cat << EOF");
    const auto& cmds = tree.list_.at(0).list_.at(0).second.list_;
    const auto& cat = std::get<Simple>(cmds.at(0));
    ASSERT_TRUE(cat.in_);
    EXPECT_EQ(cat.in_->dir_, Redirection::Kind::kHereDoc);
    EXPECT_EQ(cat.in_->name_, "EOF");
}

TEST(ParserTest, RejectsInputAfterPipe) {
    EXPECT_THROW(Parse("echo hello | cat < in"), ParserError);
    EXPECT_THROW(Parse("echo hello | (cat) < in"), ParserError);
}

}  // namespace
