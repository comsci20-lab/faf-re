@echo off
rem double-click.cmd <command> [arguments]: scfa for the files of launch\windows, which a double click runs in a
rem window that closes with them. The window stays open until a key is pressed, so that the result can be read; without a
rem console nothing waits. The exit status is the command's.
setlocal
set "SCFA_COMMAND=scfa"
rem `clean` waits for Return after its list too: a double click has no --dry-run.
set "SCFA_DOUBLE_CLICK=1"
rem Not with `call`, which would double every ^ of the arguments: scfa itself waits at its end.
"%~dp0..\scfa.cmd" %*
