#ifndef LINE_EDIT
#define LINE_EDIT

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

/**
 * @brief Single-line command line editor.
 *
 * Manages the input buffer, cursor position, prompt string,
 * and terminal rendering via ANSI escape codes.
 */
class LineEditor {
    std::string content_;  ///< Current input line buffer.
    std::string prompt_;   ///< Formatted prompt string.
    size_t cursor_pos_;    ///< Current cursor position in the buffer.

   public:
    /**
     * @brief Initializes the editor for a new command input.
     * @param code Exit code of the previous command to display in the prompt.
     */
    void Init(int code);

    /// Moves the cursor one position to the left.
    void MoveLeft();

    /// Moves the cursor one position to the right.
    void MoveRight();

    /**
     * @brief Inserts a character at the current cursor position.
     * @param ch Character to insert.
     */
    void AddChar(char ch);

    /// Deletes the word to the left of the cursor (up to the nearest space).
    void DeleteWord();

    /// Deletes one character to the left of the cursor.
    void DeleteChar();

    /// Moves the cursor to the beginning of the line.
    void ToBegin();

    /// Moves the cursor to the end of the line.
    void ToEnd();

    /// @return Read-only view of the current input string.
    [[nodiscard]] std::string_view GetContent() const;

    /// @return Current cursor position in the line.
    [[nodiscard]] size_t GetCursorPos() const;

    /**
     * @brief Replaces the line content.
     * @param content New line content.
     */
    void SetContent(std::string_view content);

    /**
     * @brief Sets the cursor to the specified position.
     * @param pos Target index in the line.
     */
    void SetCursorPos(size_t pos);

    /// Redraws the prompt and current line in the terminal.
    void ShowLine() const;

    /**
     * @brief Displays autocompletion hints and redraws the line.
     * @param list List of candidates to display.
     */
    void ShowHints(const std::vector<std::string>& list) const;

   private:
    /**
     * @brief Builds the prompt string with the directory path and exit code.
     * @param code Exit code of the previous command.
     * @param path Current working directory.
     */
    void GeneratePrompt(int code, std::filesystem::path path);

    /**
     * @brief Moves the terminal cursor and updates @ref cursor_pos_.
     * @param shift Offset (negative for left, positive for right).
     */
    void MoveCursor(int shift);

    static constexpr std::string_view ANCIIBEGIN = "\033[";
    static constexpr unsigned char LF = '\n', CL = '\r', MLEFT = 'D', MRIGHT = 'C';
};

#endif
