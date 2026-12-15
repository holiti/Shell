#ifndef AST
#define AST

/// @file
/// @brief Syntax tree and parser for shell commands.

#include "Tokenizer.h"

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

/// @brief Input or output redirection for a command or group.
struct Redirection {
    std::string name_ = "";  ///< File name or here-document delimiter.
    enum class Kind { kInput, kOutput, kAppend, kHereDoc };

    Kind dir_ = Kind::kInput;
};

using Argument = std::string;

/// @brief A command whose first argument is the command name.
struct Simple {
    std::optional<Redirection> in_;
    std::optional<Redirection> out_;

    std::vector<Argument> list_;
};

struct List;

/// @brief A nonempty parenthesized list with optional redirections.
struct Group {
    std::optional<Redirection> in_;
    std::optional<Redirection> out_;

    std::unique_ptr<List> list_;
};

using Command = std::variant<Group, Simple>;

/// @brief Commands connected by `|` in left-to-right order.
struct Pipeline {
    std::vector<Command> list_;
};

/// @brief Pipelines joined by `&&` or `||`.
struct AndOr {
    enum class Separator {
        kAnd,
        kOr,
        kNull,
    };
    /// Each separator follows its pipeline. The last one is kNull.
    std::vector<std::pair<Separator, Pipeline>> list_;
    bool is_bg_process_ = false;  ///< A trailing `&` backgrounds the entire chain.
};

/// @brief Chains separated by `;` or `&` at one nesting level.
struct List {
    std::vector<AndOr> list_;
};

/// @brief Builds a syntax tree from shell tokens.
class Parser {
   public:
    Parser(Tokenizer&&);

    /// @return The complete command list, empty for empty input.
    /// @throws ParserError On invalid syntax or conflicting redirections.
    List MakeAst();

   private:
    List ParseList();
    AndOr ParseAndOr();
    Pipeline ParsePipeline();
    Command ParseCommand();
    Group ParseGroup();
    Simple ParseSimple();
    Redirection ParseRedirection();

    static bool IsRedirection(Tokenizer::TokenType type);

    Tokenizer tk_;
};

/// @brief A syntax error detected while building the tree.
class ParserError : public std::runtime_error {
   public:
    using std::runtime_error::runtime_error;
};

#endif
