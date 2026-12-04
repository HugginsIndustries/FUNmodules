# AGENTS.md — FUNmodules (VCV Rack 2)

This document is the single source of truth for how AI agents should operate in this repo.

---

## 1) Repo Conventions for Agents

* Keep diffs **minimal**; preserve existing comments/formatting.
* Add brief comments to all changed code explaining the functionality.
* Don’t change param ranges, strings, menu text, or DSP outside the task scope.
* Quantizer invariants must hold:

  * Root-relative scale masks (no chromatic leakage)
  * Center-anchored Schmitt hysteresis (stable step latching)
  * Directional Snap from the **latched** step (one allowed degree per step)

After any code edit, always:

1. `make quick`
2. `make core_tests`
3. Summarize change + verification results
4. Add an entry to the changelog under the Unreleased section (CHANGELOG.md). Put entries in the correct section, preserving the existing formatting.

---

## 2) TL;DR bootstrap (Linux, local build)

Run this **at the start of a session** to ensure a clean env:

```bash
# The Makefile reads RACK_DIR from .env, which overrides any (possibly stale)
# RACK_DIR in the environment. If .env is missing, ask the user for their SDK
# path rather than guessing; .env.example shows the format.
test -f .env || echo "No .env: copy .env.example to .env and set RACK_DIR"

# Confirm which SDK make will use (expect the official Rack SDK, e.g. ~/dev/Rack-SDK)
make -pn | grep '^RACK_DIR'
```

**Never** use a container for builds in this repo; build locally against the official Rack SDK.

---

## 4) Agent Run Mode & Approvals

* **Access:** Full Access allowed; keep writes inside repo.

---

## 5) Build & Test

**Fast dev build** (parallel across all cores)

```bash
make quick
```

**Full build**

```bash
make -j"$(nproc)" all
```

**Core tests** (two routes):

1. **Standalone core test binary** (preferred for headless):

```bash
make -C tests
./build/core_tests
```

2. **Top-level target** (builds and runs the same binary; works without the Rack SDK):

```bash
make core_tests
```

**Success:** output includes `All core tests passed.`