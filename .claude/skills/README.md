# Agent skills

Project skills for Claude Code (and other agents that read `.claude/skills/`).
Copied unchanged from [sickn33/agentic-awesome-skills](https://github.com/sickn33/agentic-awesome-skills)
v22.6.0, commit `d09d0c6`.

| Skill | Use it for | How it starts |
| --- | --- | --- |
| `triage` | Sort GitHub issues/PRs with the labels in `docs/agents/triage-labels.md` | `/triage` only |
| `diagnosing-bugs` | Hard camera bugs and speed regressions: reproduce, measure, find the cause | auto or `/diagnosing-bugs` |
| `tdd` | Fix a bug or add a feature test-first (host tests in `ml-dev`, e.g. `filmos/sim`, `films`) | auto or `/tdd` |
| `to-prd` | Turn a chat into a spec issue on GitHub | auto or `/to-prd` |
| `to-issues` | Split a spec into small issues, with blockers | auto or `/to-issues` |
| `grilling` | Stress-test a plan one question at a time | auto or `/grilling` |
| `grill-with-docs` | Same, and writes the answers into `GLOSSARY.md` / `docs/adr/` | `/grill-with-docs` only |
| `improve-codebase-architecture` | Find modules worth deepening, as an HTML report | auto or `/improve-codebase-architecture` |
| `c-pro` | C review for the ML module and CHDK: ownership, bounds, stack use | auto or `/c-pro` |

`triage`, `to-prd`, `to-issues` and `grill-with-docs` read the config in `docs/agents/`.

## Licence

Most of these come from [mattpocock/skills](https://github.com/mattpocock/skills) (MIT), as adapted by
agentic-awesome-skills (code MIT, text CC BY 4.0). `c-pro` is a community skill from the same catalog.
Each `SKILL.md` keeps its own source and licence lines.

## Update

Copy the folder for the skill again from a newer release tag of agentic-awesome-skills and note the new
version above.
