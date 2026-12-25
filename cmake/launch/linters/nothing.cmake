# The kinds that no program here looks at, with the reason. A language that gets one leaves this file for its own.
scfa_lint_nothing(WHY "`format` and .github/workflows/format-check.yml look at C++"
  FILES "*.c" "*.cpp" "*.h" "*.hpp" "*.inl" "*.inc" .clang-format .clang-tidy .clangd)
scfa_lint_nothing(WHY "the compiler of the build reads them, and no maintained linter does"
  FILES "*.S" "*.asm" "*.rc" "*.manifest" "*.hlsl" "*.hlsli" "*.fx")
# GUARDED(lint): gersemi, the only maintained formatter of CMake, was tried here (0.30.0) and left out.
#   Why: it writes each word of a longer command line on a line of its own: 1,900 more lines in the files of launch
#     alone, and `ctest --test-dir <folder> --parallel <jobs>` is no line any more that one can read or search.
#   To change it: try the newer version on cmake/launch/checks, then give CMake a file of its own here.
scfa_lint_nothing(WHY "no maintained linter reads CMake: tests/launch has rules for the faults that we had"
  FILES "*.cmake" CMakeLists.txt)
scfa_lint_nothing(WHY "no maintained linter reads batch files: tests/launch has rules for those of launch"
  FILES "*.bat" "*.cmd")
scfa_lint_nothing(WHY "the game reads its own Lua, whose words a linter for plain Lua takes for mistakes"
  FILES "*.lua")
scfa_lint_nothing(WHY "programs with a build and tests of their own, which their workflows run"
  FILES "*.go" go.mod go.sum "*.rs" Cargo.toml Cargo.lock "*.java" "*.kts" "*.properties" "*.ts" "*.js" "*.css"
    "*.html" "*.pem")
scfa_lint_nothing(WHY "texts for people, which the review reads"
  FILES "*.md" "*.txt" LICENSE)
scfa_lint_nothing(WHY "data and settings, which the program that reads them refuses when they are wrong"
  FILES "*.json" "*.yaml" "*.yml" "*.toml" "*.xml" "*.tsv" "*.sets" "*.matches" "*.service" "*.example" "*.in"
    "*.dockerignore" Dockerfile .editorconfig .shellcheckrc .git-blame-ignore-revs .gitattributes .gitignore .gitmodules
    CODEOWNERS)
scfa_lint_nothing(WHY "changes to the code of others, exactly as git applies them"
  FILES "*.patch")
scfa_lint_nothing(WHY "pictures and packed data, which have no text"
  FILES "*.dds" "*.gz" "*.ico" "*.jpg" "*.png" "*.profdata" "*.svg")
