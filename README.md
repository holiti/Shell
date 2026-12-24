# Shell

A custom Unix-like command-line shell written in C++23.

## Features

- Execution of external commands.
- Built-in commands: `cd`, `exit`, `chuni2_cave`.
- Pipelines (`|`).
- Logical operators (`&&`, `||`).
- Command separators (`;`).
- Background processes (`&`).
- Input and output redirections (`<`, `>`, `>>`).
- Command grouping using parentheses.
- Command history.
- Terminal input handling.
- Command-line arguments.
- Configurable logging using spdlog.
- Unit testing using Google Test.

## Requirements

- Linux
- C++23 compatible compiler
- CMake 3.23 or higher

## Build

```bash
git clone https://github.com/holiti/Shell.git
cd Shell

cmake -S . -B build
cmake --build build -j
```

## Usage

Start the interactive shell:

```bash
./build/main
```

Execute a command without entering interactive mode:

```bash
./build/main -c "ls -la"
```

## Command-line options

| Option | Description |
|---|---|
| `-c <command>` | Execute a command and exit. |
| `--history <path>` | Specify the history file path. |
| `--log-file <path>` | Specify the log file path. |
| `--log-file console` | Enable console logging. |
| `--log-level <level>` | Set the logging level. |

Available logging levels: `trace`, `debug`, `info`, `warn`, `error`, `critical`, `off`.

The default logging level is `info`.

### Examples

```bash
./build/main -c "ls | grep cpp"

./build/main --history ./history.txt

./build/main --log-file console --log-level debug

./build/main --log-file ./shell.log --log-level trace
```

## Data storage

By default, history and log files are stored in:

```text
~/.cache/Shell/data/
├── history.txt
└── logs/
    └── spdlog.log
```

## Project structure

```text
Shell/
├── cmake/          # CMake configuration
├── src/
│   ├── Shell/      # Shell and process management
│   ├── Console/    # Terminal input and history
│   ├── Parser/     # Tokenizer, parser and AST
│   ├── Executor/   # Command execution
│   ├── builtin/    # Built-in commands
│   └── main.cpp    # Entry point
├── tests/          # Unit tests
├── CMakeLists.txt
└── README.md
```

## Architecture

```text
Input → Tokenizer → Parser → AST → Executor
```

- **Tokenizer** — converts input into tokens.
- **Parser** — constructs the abstract syntax tree.
- **Executor** — executes commands and pipelines.
- **Shell** — manages application components.
- **Console** — handles interactive input.
- **JobManager** — manages background processes.
- **ArgumentParser** — parses startup options.

## Testing

```bash
ctest --test-dir build --output-on-failure
```

## Libraries

- spdlog — logging.
- Google Test — unit testing.
- POSIX API — process and terminal management.

## Author

Sapranau Aliaxsei ([holiti](https://github.com/holiti))
