# Workspace Tools

This directory holds repository-level helper scripts, automation utilities, and developer tooling that support multiple projects.

## Intended Contents (As Needed)

- Build & compile verification wrappers (e.g., `arduino-cli` matrix checks across projects)
- Code formatting / linting configs and scripts
- Serial log capture or hardware inventory helper scripts
- Documentation validation checks

## Guidelines

- Do not place product-specific application code here; keep that under `projects/<product>/`.
- Document runtime prerequisites (e.g., Python version, `arduino-cli` version, OS compatibility) for any tool added.
- Avoid heavy dependencies or platform-only assumptions when a cross-platform script is practical.
- Never embed credentials, tokens, or machine-specific absolute paths in committed scripts.

## Current Status

No scripts have been added yet. Add tooling only when manual build/validation steps become repetitive or need CI enforcement.
