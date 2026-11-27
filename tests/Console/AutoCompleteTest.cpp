#include "AutoComplete.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <string>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

class AutoCompleteTest : public ::testing::Test {
   protected:
    void SetUp() override {
        orig_cwd_ = fs::current_path();
        if (const char* env = std::getenv("PATH")) {
            has_orig_path_ = true;
            orig_path_ = env;
        }

        test_root_ = fs::temp_directory_path() / "mercy_autocomplete_gtest";
        std::error_code ec;
        fs::remove_all(test_root_, ec);

        bin1_ = test_root_ / "bin1";
        bin2_ = test_root_ / "bin2";
        work_ = test_root_ / "work";
        sub_ = work_ / "sub";

        fs::create_directories(bin1_);
        fs::create_directories(bin2_);
        fs::create_directories(sub_);

        // Команды в PATH
        CreateFile(bin1_ / "my_echo");
        CreateFile(bin1_ / "my_exit");
        CreateFile(bin1_ / "other_cmd");
        CreateFile(bin2_ / "my_cat");

        // Файлы в рабочей директории
        CreateFile(work_ / "file1.txt");
        CreateFile(work_ / "file2.log");
        CreateFile(work_ / "script.sh");
        CreateFile(sub_ / "sub_file.txt");
        CreateFile(sub_ / "sub_other.txt");

        fs::current_path(work_);

        std::string fake_path = bin1_.string() + ":" + bin2_.string() + ":/nonexistent_dir_12345";
        setenv("PATH", fake_path.c_str(), 1);
    }

    void TearDown() override {
        std::error_code ec;
        fs::current_path(orig_cwd_, ec);

        if (has_orig_path_) {
            setenv("PATH", orig_path_.c_str(), 1);
        } else {
            unsetenv("PATH");
        }

        fs::remove_all(test_root_, ec);
    }

    static void CreateFile(const fs::path& path) {
        std::ofstream ofs(path);
        ofs << "";
    }

    static std::vector<std::string> Sorted(std::vector<std::string> vec) {
        std::sort(vec.begin(), vec.end());
        return vec;
    }

    fs::path orig_cwd_;
    bool has_orig_path_ = false;
    std::string orig_path_;

    fs::path test_root_;
    fs::path bin1_;
    fs::path bin2_;
    fs::path work_;
    fs::path sub_;
};

TEST_F(AutoCompleteTest, EmptyInputReturnsEmpty) {
    AutoComplete ac;
    EXPECT_TRUE(ac.FindMatches("", 0).empty());
}

TEST_F(AutoCompleteTest, PositionOutOfBoundsReturnsEmpty) {
    AutoComplete ac;
    EXPECT_TRUE(ac.FindMatches("my_", 10).empty());
}

TEST_F(AutoCompleteTest, UnsetPathDoesNotCrash) {
    unsetenv("PATH");
    AutoComplete ac;
    EXPECT_TRUE(ac.FindMatches("my_", 3).empty());
}

TEST_F(AutoCompleteTest, FindsCommandsAcrossPathAndSkipsMissingDirs) {
    AutoComplete ac;
    auto matches = Sorted(ac.FindMatches("my_", 3));
    std::vector<std::string> expected = {"my_cat", "my_echo", "my_exit"};
    EXPECT_EQ(matches, expected);
}

TEST_F(AutoCompleteTest, EmptyPathSegmentTreatedAsCurrentDir) {
    // Ведущее ':' означает текущую директорию "."
    std::string path_with_empty = ":" + bin1_.string();
    setenv("PATH", path_with_empty.c_str(), 1);

    AutoComplete ac;
    auto matches = Sorted(ac.FindMatches("scr", 3));
    std::vector<std::string> expected = {"script.sh"};
    EXPECT_EQ(matches, expected);
}

TEST_F(AutoCompleteTest, FirstWordWithSlashSearchesFilesInsteadOfPath) {
    AutoComplete ac;

    auto local_matches = Sorted(ac.FindMatches("./sc", 4));
    EXPECT_EQ(local_matches, std::vector<std::string>{"script.sh"});

    // Команды из PATH через "./" искаться не должны
    auto path_matches = ac.FindMatches("./my_", 5);
    EXPECT_TRUE(path_matches.empty());
}

TEST_F(AutoCompleteTest, FindsFilesInCurrentDirectory) {
    AutoComplete ac;
    auto matches = Sorted(ac.FindMatches("cat fi", 6));
    std::vector<std::string> expected = {"file1.txt", "file2.log"};
    EXPECT_EQ(matches, expected);
}

TEST_F(AutoCompleteTest, FindsAllEntriesAfterTrailingSpace) {
    AutoComplete ac;
    auto matches = Sorted(ac.FindMatches("cat ", 4));
    std::vector<std::string> expected = {"file1.txt", "file2.log", "script.sh", "sub"};
    EXPECT_EQ(matches, expected);
}

TEST_F(AutoCompleteTest, FindsFilesInSubdirectory) {
    AutoComplete ac;
    auto matches = Sorted(ac.FindMatches("cat sub/sub_", 12));
    std::vector<std::string> expected = {"sub_file.txt", "sub_other.txt"};
    EXPECT_EQ(matches, expected);
}

TEST_F(AutoCompleteTest, NonExistentDirectoryDoesNotThrow) {
    AutoComplete ac;
    auto matches = ac.FindMatches("cat no_such_dir/fi", 18);
    EXPECT_TRUE(matches.empty());
}

TEST_F(AutoCompleteTest, FindsMatchesWithCursorInMiddleOfLine) {
    AutoComplete ac;
    // Курсор стоит сразу после "fi" (индекс 6)
    auto matches = Sorted(ac.FindMatches("cat fi other_arg", 6));
    std::vector<std::string> expected = {"file1.txt", "file2.log"};
    EXPECT_EQ(matches, expected);
}

TEST_F(AutoCompleteTest, CompleteStringReplacesCommand) {
    AutoComplete ac;
    std::string line = "my_e";
    size_t new_pos = ac.CompleteString(line, 4, "my_echo");

    EXPECT_EQ(line, "my_echo");
    EXPECT_EQ(new_pos, 7U);
}

TEST_F(AutoCompleteTest, CompleteStringCommandWithCursorInMiddleAndTrailingArgs) {
    AutoComplete ac;
    std::string line = "my_e arg1 arg2";
    size_t new_pos = ac.CompleteString(line, 2, "my_echo");

    EXPECT_EQ(line, "my_echo arg1 arg2");
    EXPECT_EQ(new_pos, 7U);
}

TEST_F(AutoCompleteTest, CompleteStringPreservesDirectoryPrefix) {
    AutoComplete ac;
    std::string line = "cat sub/sub_f";
    size_t new_pos = ac.CompleteString(line, line.size(), "sub_file.txt");

    EXPECT_EQ(line, "cat sub/sub_file.txt");
    EXPECT_EQ(new_pos, line.size());
}

TEST_F(AutoCompleteTest, CompleteStringPreservesLeadingDotSlashForLocalCommand) {
    AutoComplete ac;
    std::string line = "./sc";
    size_t new_pos = ac.CompleteString(line, line.size(), "script.sh");

    EXPECT_EQ(line, "./script.sh");
    EXPECT_EQ(new_pos, 11U);
}

TEST_F(AutoCompleteTest, CompleteStringAfterSpaceInsertsFilename) {
    AutoComplete ac;
    std::string line = "cat ";
    size_t new_pos = ac.CompleteString(line, 4, "file1.txt");

    EXPECT_EQ(line, "cat file1.txt");
    EXPECT_EQ(new_pos, 13U);
}
