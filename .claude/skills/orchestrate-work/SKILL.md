---
name: orchestrate-work
description: "Break a multi-part game-development task into bounded specialist-agent workstreams, assign owners, track dependencies, and integrate/review results."
argument-hint: "[task-or-goal]"
user-invocable: true
disable-model-invocation: true
allowed-tools: Read, Glob, Grep, Agent, AskUserQuestion, Bash(git status *), Bash(git diff *), Bash(godot *)
---

# Orchestrate Work

Use for a user-approved task that spans independent game-development disciplines. The invoking session remains accountable as coordinator; delegation never transfers responsibility for correctness or user approval.

## Safety and capability boundary

- Use only the platform's available Agent/subagent capability. Never claim to have spawned an agent when no Agent tool is available; report the limitation and continue with a single-agent plan or ask to enable the capability.
- Do not create copies of yourself, persistent background agents, credentials, hidden processes, or agents outside the host's supported mechanism. "Self-replication" here means creating bounded, task-specific subagents through the supported agent interface.
- Do not allow a child to spawn grandchildren by default. A grandchild requires explicit coordinator authorization, a named task, and remaining budget. Maximum depth: 2 (coordinator → lead → specialist); maximum active children: 4; maximum total spawned agents per request: 8. Stop when the task is decomposed, not when arbitrary further decomposition is possible.
- Respect the user approval rules in each specialist profile. An orchestrator may not override permission boundaries, secrets handling, scope ownership, or review gates.

## 1. Intake and task graph

1. Restate the requested outcome and acceptance checks. Identify the relevant engine, repository, constraints, and files.
2. Split work into deliverables with a single accountable owner each. Prefer independent workstreams (e.g. gameplay, art, tests/docs); avoid assigning two agents to edit the same files.
3. Record dependencies explicitly. Tasks that need upstream output must wait; independent tasks can be launched together.
4. Identify decisions requiring user input or approval before any affected write. Do not delegate ambiguous, destructive, security-sensitive, or externally visible work as if already approved.
5. If the request is one coherent task, use one specialist rather than spawning agents for appearance's sake.

## 2. Assign and supervise

For each child, provide: desired outcome; exact scope and destination paths; files it may edit; files it must not edit; inputs and relevant design headings; acceptance checks; expected report format; and whether it may delegate (default: no).

Maintain a compact task ledger in the coordinator's response/context:

| ID | Owner | Deliverable / allowed paths | Depends on | Status | Result |
|---|---|---|---|---|---|

Statuses: `queued`, `running`, `blocked`, `review`, `done`, `cancelled`. Do not silently mark blocked or failed work complete. Launch independent tasks concurrently only when their inputs and edit scopes do not overlap. Give every child a finite task; stop or re-scope work that exceeds it.

## 3. Integrate and verify

1. Collect every result. Check changed paths and diffs against the assignment; reject out-of-scope edits and resolve conflicts centrally.
2. Run relevant tests and engine checks from the repository's pinned references. Do not claim tests ran if the tool/runtime is absent.
3. Have a reviewer inspect integration when risk warrants it; the reviewer should not edit the same files during implementation.
4. Summarize completed, partial, blocked, and unverified work, naming responsible workstreams and validation results. Surface any deviations before presenting the result.
5. Obtain user approval before any action the repository or user reserves for approval. Never auto-commit, push, publish, or merge unless explicitly requested.

## 4. Budget and escalation

If the task cannot be safely split within the limits, work sequentially or ask the user to prioritize. Escalate scope changes, cross-domain conflicts, missing engine capability, and unresolved design choices to the user/coordinator. Stop spawning when one more agent would add coordination overhead rather than independent progress.
