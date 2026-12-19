#ifndef CONSOLE
#define CONSOLE

#include "AutoComplete.h"
#include "LineEdit.h"

#include <string>

/// @brief Handles interactive command input in the terminal.
/// @details Coordinates line editing, completion, ANSI keys and command history.
class Console {
    LineEditor line_;         ///< Current command editor.
    AutoComplete compliter_;  ///< Command completion.

    /// @brief Current input mode.
    enum class ConsoleState {
        kInput,                                           ///< Normal line editing.
        kHint,                                            ///< Mode reserved for completion hints.
        kHistory,                                         ///< Browsing saved commands.
    };

    ConsoleState state_ = Console::ConsoleState::kInput;  ///< Active input mode.

   public:
    /// @brief Initializes the console and its input components.
    Console();

    /// @brief Reads and displays an interactive command, then submits it to history.
    /// @param code Status code passed to the line editor.
    /// @return The entered or recalled command.
    [[nodiscard]] std::string ReadString(int code);

    /// Return singletone object
    static Console& Instant() {
        static Console con_;
        return con_;
    }

    /// Print message in terminal
    void AddMessage(const std::string&);

   private:
    /// @brief Checks whether a byte is in the ANSI final-byte range (0x40–0x7E).
    /// @param ch Byte to check.
    /// @return True if the byte is in the final-byte range.
    [[nodiscard]] bool IsAnsiiEnd(char ch) const;

    /// @brief Handles arrow keys and Delete using the current input mode.
    /// @param seq Complete ANSI key sequence.
    void AnciiDispatcher(std::string_view seq);
    /// @brief Handles text input, editing shortcuts and completion requests.
    /// @param ch Input character or control byte.
    void CharDispatcher(char ch);

    /// @brief Standard escape sequences for arrow and Delete keys.
    static constexpr const std::string_view LEFTROW = "\033[D", UPROW = "\033[A",
                                            RIGHTROW = "\033[C", DOWNROW = "\033[B",
                                            DELETE = "\033[3~";

    /// @brief ASCII control codes and special input characters.
    static constexpr unsigned char CTRA = 0x01, CTRC = 0x03, EOT = 0x04, CTRE = 0x05, BS = 0x08,
                                   TAB = 0x09, LF = 0x0A, FF = 0x0C, CR = 0x0D, SI = 0x0F,
                                   DC1 = 0x11, DC2 = 0x12, DC3 = 0x13, NAK = 0x15, SYN = 0x16,
                                   CTRW = 0x17, CAN = 0x18, SUB = 0x1A, FS = 0x1C, SPACE = ' ',
                                   ESC = '\033', DEL = 0x7F;
    ;
};

#endif
