#ifndef AUTOCOMPLETE
#define AUTOCOMPLETE

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

/**
 * @brief Provides command and file autocompletion.
 *
 * Searches for matching commands in directories from PATH
 * and files in the current working directory.
 */
class AutoComplete {
    using find_result = std::vector<std::string>;
    std::vector<std::filesystem::directory_entry> PATH;

   public:
    /**
     * @brief Initializes autocomplete using the PATH environment variable.
     */
    AutoComplete();

    /**
     * @brief Finds autocomplete candidates for the word at the cursor.
     *
     * @param[in] str Current command line.
     * @param[in] position Cursor position in the command line.
     * @param[in] path Current working directory.
     * @return List of matching command or file names.
     */
    find_result FindMatches(
        std::string_view str, size_t position, std::filesystem::path& path) const;

   private:
    /**
     * @brief Parses the PATH environment variable into directories.
     * @param[in] str Colon-separated directory list.
     */
    void ParsePATH(std::string_view str);

    /**
     * @brief Checks whether a name matches the given prefix.
     * @param[in] a Name to check.
     * @param[in] b Search prefix.
     * @return true if a starts with b, otherwise false.
     */
    bool Compare(std::string_view a, std::string_view b) const;

    /**
     * @brief Searches for matching commands in PATH directories.
     * @param[in] str Command name prefix.
     * @param[out] res Found command names.
     */
    void FindCommand(std::string_view str, find_result& res) const;

    /**
     * @brief Searches for matching files in a directory.
     * @param[in] str File name prefix.
     * @param[in] dir Directory to search in.
     * @param[out] res Found file names.
     */
    void FindFile(std::string_view str, const std::filesystem::path& dir, find_result& res) const;
};

#endif
