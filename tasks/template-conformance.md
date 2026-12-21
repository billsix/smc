# Container template conformance: CONTAINER_CMD

**Status:** in progress (fleet check, William Emerison Six <billsix@gmail.com>,
2026-12-21: "go ahead with the fleet conformance check")

**Priority:** 6

**Difficulty:** 1

**Source:** github.com/billsix/runClaudeInContainer
`tasks/review/2026/12/21/fleet-template-conformance.md`, finding 6.

## BLUF

The Makefile sets `CONTAINER_CMD = podman`, so neither a host with only Docker nor a
command-line override (`make CONTAINER_CMD=docker`) is honoured the way the template's
`CONTAINER_CMD ?= $(shell command -v podman … || echo docker)` is. Done means the
template line is in place and `make -n` still produces the same podman commands.

## Open questions

None.
