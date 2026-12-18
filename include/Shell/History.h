
#ifndef HISTORY
#define HISTORY

#include <cstddef>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

/// @brief File-backed command history.
class HistoryLog {
   public:
    /// Opens and indexes the history file.
    HistoryLog(const std::string& file);

    /// Appends a non-empty line without embedded newlines.
    void AddLine(std::string_view line);
    /// Reads a line; index 0 is the newest. Returns empty on invalid index.
    [[nodiscard]] std::string GetLine(size_t idx);
    /// Returns the number of indexed lines.
    [[nodiscard]] size_t GetSize() const;

    /// Closes the history file.
    virtual ~HistoryLog();

   private:
    std::fstream file_;
    std::vector<std::streampos> lines_;  ///< Line start positions.
};

/// @brief Command history navigation.
class History : HistoryLog {
   public:
    /// Opens the history file.
    History(const std::string& file = "./data/ShellLog.log");

    /// Saves the current draft.
    void SaveCmd(std::string_view cmd);
    /// Appends a non-empty command without newlines.
    void WriteCmd(std::string_view cmd);

    /// Moves toward newer commands.
    [[nodiscard]] std::string NextCmd();
    /// Moves toward older commands.
    [[nodiscard]] std::string PrevCmd();

    /// Resets navigation and clears the draft.
    void Init();

   private:
    size_t current_idx_ = 0;  ///< 0 is the draft, 1 is the newest command.
    std::string current_cmd_ = "";

    /// Returns the selected command or draft.
    [[nodiscard]] std::string CurrentCmd();
};

#endif
