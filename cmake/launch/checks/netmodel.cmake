# The tests of tools/netmodel, and its build without a warning.
scfa_check_setup("cargo --version")
scfa_check_needs(PROGRAMS cargo)
scfa_check_run(cmake -E chdir tools/netmodel cargo test --locked --release)
scfa_check_run(cmake -E chdir tools/netmodel cmake -E env "RUSTFLAGS=-D warnings" cargo build --locked --release)
