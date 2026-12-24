#ifndef ARG_PARSER
#define ARG_PARSER

#include "spdlog/spdlog.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

/**
 * @brief Parses shell command-line arguments.
 */
class ArgumentParser {
   public:
    /**
     * @brief Shell startup configuration.
     */
    struct Arguments {
        std::optional<std::string> cmd_;  ///< Command to execute.
        bool history_binary_ = false;     ///< Enable binary history format.

        std::string history_file_ = SHELL_DATA_DIR "/history.txt";  ///< History file path.
        std::string spdlog_file_ =
            SHELL_DATA_DIR "/logs/spdlog.log";                      ///< Log file path or "console".

        std::optional<spdlog::level::level_enum> spdlog_level_;     ///< Logging level.
    };

    /**
     * @brief Parses command-line arguments.
     * @param argc Number of arguments.
     * @param argv Array of arguments.
     * @return Shell startup configuration.
     * @throws std::invalid_argument Invalid or duplicate argument.
     */
    Arguments Parse(int argc, char** argv);

   private:
    /**
     * @brief Checks whether an option requires a value.
     */
    static bool IsOneArg(std::string_view);

    static const std::vector<std::string_view> one_arg;   ///< Options with a value.
    static const std::vector<std::string_view> zero_arg;  ///< Options without a value.
};

#endif
