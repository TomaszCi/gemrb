#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2027 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""PreToolUse hook for Bash: refuses at once the commands that the safety check would hold for an approval.

Such a command waited 8 hours in stage 13 of WS-11 and 7 hours in stage 1 of WS-14. A refusal comes back to the
agent in the same second, and it goes on as "Safe removal" in migration/blood/stage.md says.

    no_stall.py --test     runs the self-check
"""

import json
import re
import sys

# rm with -r or -f, and a path with a variable, ~, a wildcard or braces
RISKY_RM = re.compile(r"(^|[;&|(\s])rm\s+(-\w+\s+)*-\w*[rfR]\w*\s[^;&|\n]*[$~*{]")
# the check reads the text of a heredoc too, so a long one is refused whatever it does
MOST_LINES = 15


def refusal(command):
	if RISKY_RM.search(command):
		return "rm -r or rm -f with a variable, ~, a wildcard or braces in the path"
	if "<<" in command and command.count("\n") >= MOST_LINES and not command.lstrip().startswith("git commit"):
		return f"a heredoc of more than {MOST_LINES} lines: write the file with the Write tool and start it by its full path"
	return None


def self_check():
	for command in ("rm -rf $TMP/x", "cd a && rm -r ~/x", "rm -fr build/*", "rm -rf /tmp/{a,b}", "python3 - <<EOF\n" + "x\n" * 20 + "EOF"):
		assert refusal(command), command
	for command in ("rm -r /tmp/copy-1", "rm build/a.log", "git rm -r blood/old", "ls *.md", "git commit -F - <<EOF\n" + "x\n" * 20 + "EOF",
		"cat <<EOF\nshort\nEOF"):
		assert not refusal(command), command
	print("ok")


def main():
	if "--test" in sys.argv:
		return self_check()
	reason = refusal(json.load(sys.stdin).get("tool_input", {}).get("command", ""))
	if reason:
		json.dump({"hookSpecificOutput": {"hookEventName": "PreToolUse", "permissionDecision": "deny",
			"permissionDecisionReason": f"Refused, not held for an approval: {reason}. See \"Safe removal\" in migration/blood/stage.md. "
			"Do not bring it past this check in another form."}}, sys.stdout)


if __name__ == "__main__":
	main()
