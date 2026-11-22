#ifndef CONSOLE_FIELD
#define CONSOLE_FIELD

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

/**
 * @brief Requests the current cursor position from the terminal.
 * @return Current cursor row.
 */
int GetCursorPosition();

/**
 * @brief Base class for terminal interface fields.
 *
 * Provides cursor positioning, clearing and redrawing functionality.
 */
class Field {
    int min_x_ = 0;
    int size_x_ = 1;
    int cur_x_ = 0, cur_y_ = 0;

   protected:
    int row_size_ = 0;

   public:
    /** @brief Sets the terminal row width. */
    void SetRowSize(int size);

    /** @brief Initializes the field at the specified row. */
    void Init(int x);

    /** @brief Moves the cursor to the specified field coordinates. */
    void Move(int row, int column);

    /** @brief Places the terminal cursor at the current field position. */
    void FocusOn() const;

    /** @brief Clears the field contents from the terminal. */
    void ClearSpace();

    /** @brief Redraws the field with the specified text. */
    void ReDraw(std::string_view str);

   private:
    static constexpr unsigned char ESC = '\033';
    static constexpr const std::string_view kANCIIBEGIN = "\033[";
};

/**
 * @brief Manages the command-line input field.
 *
 * Supports character insertion, deletion and cursor navigation.
 */
class CommandField : public Field {
    std::string buffer_;
    size_t position_;
    size_t prompt_len_ = 0;

   public:
    /** @brief Defines the direction of cursor movement. */
    enum class MoveSide { kLeft, kRight };

    /**
     * @brief Initializes the command field and its prompt.
     * @param x Starting row of the field.
     * @param code Command execution status code.
     * @param path Current working directory.
     */
    void Init(int x, int code, std::filesystem::path& path);

    /** @brief Inserts a character at the cursor position. */
    void AddChar(char ch);

    /** @brief Moves the cursor left or right. */
    void Move(MoveSide side);

    /** @brief Deletes the character before the cursor. */
    void DeleteChar();

    /** @brief Deletes the previous word. */
    void DeleteWord();

    /** @brief Moves the cursor to the beginning of the command. */
    void ToBegin();

    /** @brief Moves the cursor to the end of the command. */
    void ToEnd();

    /** @brief Removes the command contents while preserving the prompt. */
    void ClearContent();

    /** @brief Returns the command text without the prompt. */
    [[nodiscard]] std::string_view GetString() const;

    /** @brief Returns the cursor position relative to the command text. */
    [[nodiscard]] size_t CursorPosition() const;

   private:
    /** @brief Builds the command prompt. */
    std::string Prompt(int code, std::filesystem::path& path) const;

    /** @brief Updates the terminal cursor position. */
    void UpdateCursor();

    /** @brief Finds the beginning of the word before the cursor. */
    size_t LastWord() const;
};

/**
 * @brief Displays and manages autocomplete suggestions.
 *
 * Supports navigating through the available hints and selecting one.
 */
class HintField : public Field {
    struct Hint {
        int x_ = 0, y_ = 0;
        std::string content_ = "";

        Hint() = default;
        Hint(int, int, std::string_view);
    };

    std::vector<Hint> hints_;
    size_t frame_pos_ = 0;
    size_t hint_pos_ = 0;

   public:
    /**
     * @brief Initializes the hint field with autocomplete suggestions.
     * @param x Starting row of the field.
     * @param list Available suggestions.
     */
    void Init(int x, std::vector<std::string>& list);

    /** @brief Selects the next suggestion. */
    void Next();

    /** @brief Selects the previous suggestion. */
    void Back();

    /** @brief Returns the currently selected suggestion. */
    std::string Select() const;

    /** @brief Redraws the visible suggestions. */
    void ReDraw();

   private:
    static constexpr size_t kMAXHINT = 10;
};

#endif
