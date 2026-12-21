# Project Overview

Advent of Code 2026 puzzles and solutions in modern C++ (C++26, GCC 16 only:
the testrunner submodule finds tests with C++26 reflection).
The goal of the project is learning and discovering new C++ features.
See README.md for the full workflow.

## General structure

- Each puzzle day lives in a folder named 01..25, created with `./new_day.sh <day> "<Title>"`
- Each day has `day_DD.cc`, `sample.txt` and an optional (git-ignored) `input.txt`
- Puzzle data is compiled in with `#embed`; there is no file I/O
- Solutions live in `namespace DayDD`; tests in a nested namespace named after the
  puzzle title, e.g. Day 1 "Historian Hysteria" -> `Day01::Historian_Hysteria::sample`
  and `Day01::Historian_Hysteria::input`
- Tests are `[[=test]] void name()` functions; each test namespace ends with
  `consteval { register_tests(); }` and each `.cc` file needs its own test namespace
- Shared helpers live in `utils/` and are tested in `utils/utils_test.cc`

## Building and testing

- `ninja` builds `build/advent2026`; `ninja test` builds and runs all tests
- All tests with timing: `./build/advent2026 -v -t`
- Tests by name prefix: `./build/advent2026 -v -t -1 Day12`
- After adding or removing a `.cc` file by hand, run `./configure.sh`
- Fix all compiler warnings (`-Werror`)

## Coding standards

- Modern C++26: ranges, `std::print`/`std::format`, `constexpr` where possible
- Prefer range algorithms, views and folds over raw loops
- No abbreviations where possible; expressive function and variable names
- Naming follows the standard library: `snake_case` functions and variables;
  `PascalCase` types, enumerators and namespaces; `UPPER_CASE` constants and
  template parameters; private data members end in `_`
- Minimize comments; make the code self-explanatory
- Small functions; `const` and `constexpr` wherever possible
- Format with `clang-format` (test sections stay in `// clang-format off`, since
  clang-format mangles `[[=test]]`)

## Benchmarking

Benchmark with tests that use `input.txt`. Tests run fast, so use `hyperfine`
and always rebuild first:
`ninja && hyperfine "./build/advent2026 -1 Day20"`
