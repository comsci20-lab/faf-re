# The text of the pull request: its evidence, sim impact and testing.
scfa_check_needs(TEXT)
scfa_changed_files(files)
scfa_check_run(node -e "const [body, ...files] = process.argv.slice(1)
const errors = require('./.github/scripts/pr-sim-impact.js').check(require('fs').readFileSync(body, 'utf8'), files)
console.log(errors.join('\\n') || 'The text is complete.')
process.exitCode = errors.length ? 1 : 0" "${SCFA_CHECK_TEXT}" ${files})
