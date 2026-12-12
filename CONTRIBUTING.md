# Contributing to AH-V2X

## 1. Purpose

This document establishes the scientific, technical, editorial, and reproducibility standards for the development and evaluation of AH-V2X.

All contributions must preserve research integrity, methodological transparency, and experimental traceability.

## 2. Language and Editorial Standards

- All technical content must be written in English.
- Do not use em dashes or en dashes.
- Use standard ASCII hyphens only when necessary.
- Prefer colons, commas, parentheses, or separate sentences where appropriate.
- Maintain natural, precise, and professional scientific writing.
- Use consistent terminology throughout the repository.
- Apply these standards to source code comments, documentation, commit messages, experimental reports, tables, figures, and manuscripts.

## 3. Scientific Integrity

- Never fabricate, manipulate, or selectively omit experimental results.
- Clearly distinguish observed results, theoretical calculations, hypotheses, and proposed experiments.
- Document unsuccessful experiments and unexpected results.
- Report methodological limitations and unresolved inconsistencies.
- Support scientific conclusions with verifiable evidence.
- Do not claim experimental validation before the corresponding experiments have been executed and evaluated.

## 4. Source Code Preservation

- Preserve the original published release and its corresponding source code.
- Conduct revision activities in dedicated development branches.
- Never overwrite historical experimental evidence.
- Do not modify the original algorithm during diagnostic instrumentation.
- Document and justify every modification affecting algorithmic behavior.
- Review source code differences before committing changes.

## 5. Experimental Organization

Each experiment must have a unique identifier and a dedicated directory.

The experimental documentation should include, where applicable:

- README.md
- protocol.md
- audit_report.md
- Configuration files
- Execution scripts
- Validation scripts
- Results summaries
- Statistical analysis
- Figures and tables
- Experimental conclusions

Experiment identifiers must remain consistent throughout the project.

## 6. Reproducibility

Every experimental campaign must document:

- Research objective and hypothesis.
- Independent, dependent, and controlled variables.
- Software and dependency versions.
- Effective runtime configuration.
- Random seeds and random number generator settings.
- Simulation scenarios and workloads.
- Build and execution commands.
- Source code revision.
- Relevant executable and dependency checksums.
- Raw result locations.
- Data processing and statistical analysis procedures.
- Known limitations and experimental deviations.

Preserve raw experimental results separately from processed and aggregated results.

## 7. Implementation Standards

- Use descriptive English identifiers.
- Follow the established project coding conventions.
- Avoid unnecessary dependencies.
- Preserve backward compatibility where appropriate.
- Validate configuration parameters.
- Implement explicit error handling.
- Separate diagnostic instrumentation from algorithmic behavior.
- Avoid introducing unintended random number draws or changes in simulation event scheduling.

## 8. Experimental Validation

- Define validation criteria before executing experiments.
- Verify accounting invariants and configuration consistency.
- Distinguish application-level transmission requests from physical-layer transmissions.
- Compare diagnostic-enabled and diagnostic-disabled executions under matched conditions.
- Report failed validation checks explicitly.
- Do not mark an experiment as completed until its acceptance criteria have been satisfied.

## 9. Version Control

Use descriptive commit messages following the Conventional Commits structure.

Examples:

- docs(exp01): document experimental protocol
- feat(exp01): add diagnostic instrumentation
- test(exp01): validate transmission accounting
- fix(acm): correct decision counter handling
- refactor(acm): reorganize reliability estimation

Keep commits focused on clearly defined changes.

Do not merge experimental revisions into the main branch before scientific and technical validation.

## 10. AI-Assisted Development

AI-assisted contributions must comply with all repository standards.

AI tools must:

- Inspect the existing implementation before proposing changes.
- Use actual repository paths, identifiers, and configuration parameters.
- Avoid inventing source files, experimental results, or dependencies.
- Respect the explicitly defined scope of each task.
- Report modified files and explain the purpose of each modification.
- Identify assumptions, limitations, and unresolved issues.
- Distinguish implemented functionality from proposed functionality.
- Never modify historical evidence.
- Never commit, push, or merge changes without explicit authorization.

All AI-generated contributions require human review.

## 11. Publication and Research Ethics

Public documentation must not expose confidential reviewer correspondence, personal information, credentials, or restricted research materials.

Experimental findings must be reported accurately, including findings that contradict the original hypothesis.

Scientific transparency and reproducibility take precedence over favorable performance outcomes.
