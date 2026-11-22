#include "AutoComplete.h"

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <unistd.h>
#include <vector>

namespace fs = std::filesystem;

class AutoCompleteTest : public ::testing::Test {
   protected:
    fs::path root_;
    fs::path bin1_;
    fs::path bin2_;
    fs::path cwd_;

    std::optional<std::string> old_path_;

    void SetUp() override {
        static std::atomic<unsigned long long> counter{0};

        const auto test_id =
            std::string(::testing::UnitTest::GetInstance()->current_test_info()->name());
        root_ = fs::temp_directory_path() / ("autocomplete_test_" + std::to_string(::getpid()) +
                                             "_" + std::to_string(counter++) + "_" + test_id);

        bin1_ = root_ / "bin1";
        bin2_ = root_ / "bin2";
        cwd_ = root_ / "cwd";

        fs::create_directories(bin1_);
        fs::create_directories(bin2_);
        fs::create_directories(cwd_);

        if (const char* value = std::getenv("PATH"); value != nullptr) {
            old_path_ = value;
        }

        const std::string test_path = bin1_.string() + ":" + bin2_.string();
        ASSERT_EQ(::setenv("PATH", test_path.c_str(), 1), 0) << "Failed to set PATH for the test";
    }

    void TearDown() override {
        if (old_path_.has_value()) {
            ::setenv("PATH", old_path_->c_str(), 1);
        } else {
            ::unsetenv("PATH");
        }

        std::error_code ec;
        fs::remove_all(root_, ec);
    }

    void CreateFile(const fs::path& file) {
        fs::create_directories(file.parent_path());
        std::ofstream output(file);
        ASSERT_TRUE(output.is_open()) << "Cannot create file: " << file;
        output << "test";
    }

    std::vector<std::string> Complete(
        std::string_view input, std::size_t position, const fs::path& working_directory) {
        // FindMatches currently accepts a non-const path reference.
        fs::path path = working_directory;
        AutoComplete completer;
        return completer.FindMatches(input, position, path);
    }

    std::vector<std::string> Complete(std::string_view input, std::size_t position) {
        return Complete(input, position, cwd_);
    }

    static void ExpectSameMatches(
        std::vector<std::string> actual, std::vector<std::string> expected) {
        std::sort(actual.begin(), actual.end());
        std::sort(expected.begin(), expected.end());
        EXPECT_EQ(actual, expected);
    }
};

TEST_F(AutoCompleteTest, FindsCommandsInAllPathDirectories) {
    CreateFile(bin1_ / "foo");
    CreateFile(bin1_ / "foobar");
    CreateFile(bin1_ / "bar");
    CreateFile(bin2_ / "food");

    const auto result = Complete("fo", 2);

    ExpectSameMatches(result, {"foo", "foobar", "food"});
}

TEST_F(AutoCompleteTest, FindsFilesInCurrentDirectory) {
    CreateFile(cwd_ / "foo.txt");
    CreateFile(cwd_ / "foobar.txt");
    CreateFile(cwd_ / "bar.txt");

    const std::string input = "echo foo";
    const auto result = Complete(input, input.size());

    ExpectSameMatches(result, {"foo.txt", "foobar.txt"});
}

TEST_F(AutoCompleteTest, FindsFilesInSpecifiedSubdirectory) {
    CreateFile(cwd_ / "subdir" / "foo.txt");
    CreateFile(cwd_ / "subdir" / "foobar.txt");
    CreateFile(cwd_ / "other" / "foo.txt");

    const std::string input = "echo subdir/foo";
    const auto result = Complete(input, input.size());

    ExpectSameMatches(result, {"foo.txt", "foobar.txt"});
}

TEST_F(AutoCompleteTest, IgnoresDirectories) {
    fs::create_directories(cwd_ / "foo_dir");
    CreateFile(cwd_ / "foo_file");

    const std::string input = "echo foo";
    const auto result = Complete(input, input.size());

    ExpectSameMatches(result, {"foo_file"});
}

TEST_F(AutoCompleteTest, DoesNotReturnNamesWithoutMatchingPrefix) {
    CreateFile(cwd_ / "bar.txt");
    CreateFile(cwd_ / "baz.txt");

    const std::string input = "echo fo";
    const auto result = Complete(input, input.size());

    EXPECT_TRUE(result.empty());
}

TEST_F(AutoCompleteTest, FindsWholeWordWhenCursorIsInsideIt) {
    CreateFile(cwd_ / "foobar");
    CreateFile(cwd_ / "foobar_extra");
    CreateFile(cwd_ / "foobaz");

    const std::string input = "echo foobar";
    const auto result = Complete(input, 7);

    // The implementation uses the whole token around the cursor as a prefix.
    ExpectSameMatches(result, {"foobar", "foobar_extra"});
}

TEST_F(AutoCompleteTest, ReturnsEmptyForEmptyInput) {
    EXPECT_TRUE(Complete("", 0).empty());
}

TEST_F(AutoCompleteTest, ReturnsEmptyWhenCursorIsPastEnd) {
    const std::string input = "echo foo";
    EXPECT_TRUE(Complete(input, input.size() + 1).empty());
}

TEST_F(AutoCompleteTest, ReturnsEmptyForNonexistentDirectory) {
    const std::string input = "echo foo";
    const fs::path missing_directory = root_ / "does_not_exist";

    EXPECT_TRUE(Complete(input, input.size(), missing_directory).empty());
}
