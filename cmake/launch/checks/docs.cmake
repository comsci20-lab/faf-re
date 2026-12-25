# The index of docs/, the pages that tools write from data, and the website with no dead link.
scfa_check_run(python3 tools/docs/index.py render --check)
scfa_lock(tmp/docs-site)
scfa_check_run(python3 tools/docs/build.py site --out tmp/docs-site)
scfa_unlock(tmp/docs-site)
scfa_check_only_on_github("a pull request's pages are taken as they are, and master's are written and pushed there"
  "tools/docs/build.py release" "tools/docs/build.py next"
  "echo" "exit" "key=" "umask" "export GIT_SSH_COMMAND" "remote=" "title=" "git -c user.name" "git push" "done"
  "if" "fi" "for attempt")
