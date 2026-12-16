# E9.2 · Simulation SDK

Branch `codex/e92-simulation-ecs` starts at the confirmed default branch
`origin/codex/simulation-campus` at `639d1aaf81e6eb18a2c43836229ac250dc25e6f0`.
No open PRs or AGENTS.md in this SDK. The independent supply and network
work at `29768733799193133b63cf1a82718b179cfd53ea` stays in its own tree.
Check coexistence on an isolated copy. No changes to other SDKs.

Engine reference `08bcf4323df35bcc79960bf6eb946b77d1edd8e0`. Solver,
optimizer, validation, random and hash primitives match the existing
lock. Add the actual engine ECS header. Keep the process solver transient
and make authoritative scenario state inspectable in an existing World.
