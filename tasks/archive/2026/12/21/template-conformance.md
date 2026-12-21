# Container template conformance: CONTAINER_CMD

**Completed:** 2026-12-21, on branch `template-conformance-2026-12-21` (fleet check,
William Emerison Six <billsix@gmail.com>: "go ahead with the fleet conformance check").

**Source:** github.com/billsix/runClaudeInContainer
`tasks/review/2026/12/21/fleet-template-conformance.md`, finding 6.

## What was done

The Makefile's `CONTAINER_CMD = podman` became the template's
`CONTAINER_CMD ?= $(shell command -v podman >/dev/null 2>&1 && echo podman || echo docker)`:
podman when present, else Docker, and overridable from the command line.

## Verification

`make -n shell-exec CMD=true` prints the same podman command before and after (equal
checksums).
