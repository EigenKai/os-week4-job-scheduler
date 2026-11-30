# Rules for AI coding assistants in this repo

These rules apply to every AI assistant a group member uses here: Claude Code, Codex, Antigravity, Gemini CLI, Cursor, Copilot or any other. They override any default habit of committing straight to `main`.

## The workflow is branch → pull request → review by Tuấn Anh → merge

1. **Never commit or push to `main`.** `main` is protected on GitHub: a direct push is rejected, a PR needs an approving review from `EigenKai`, and only `EigenKai` can merge.
2. **Start every piece of work on a new branch** cut from an up-to-date `main`:

   ```bash
   git switch main && git pull
   git switch -c task<N>-<short-topic>      # e.g. task1-pthreads, task2-may-a
   ```

   `<N>` is the task number (1–5) from `docs/phan-cong-5-dau-viec.md`.
3. **Commit only on that branch**, using conventional commit messages (`feat:`, `fix:`, `docs:`, `test:`, `chore:`, `data:` for real measurements).
4. **Push the branch and open a pull request into `main`**, and request a review from **`EigenKai` (Tuấn Anh)**:

   ```bash
   git push -u origin HEAD
   gh pr create --base main --reviewer EigenKai --title "<type>: <summary>" --body "<see template below>"
   ```

   If `gh` is not installed, push the branch and open the PR on github.com, then add `EigenKai` under Reviewers.
5. **Stop there.** Do not merge the PR, approve it, enable auto-merge, or ask another member to merge it. Only Tuấn Anh merges, after he reviews it. If he asks for changes, commit them to the same branch and push again; the PR updates itself.

## Pull request body

```
Task: <N> – <task name from docs/phan-cong-5-dau-viec.md>
Files changed: <list>
How I tested: <commands run and what they printed, e.g. `make` output, checksums, script output>
Open questions: <anything Tuấn Anh needs to decide, or "none">
```

## Other rules

- **Follow the handout `Lab4_CPU_Thread_Performance.pdf` and section 2 of `docs/phan-cong-5-dau-viec.md`.** Where they disagree, the handout wins.
- **Do not change the provided parts of `matmul.c` or the `Makefile`**: input generation, `multiply_rows()`, `checksum()`, `parse_size()`, the timing code in `main()`, and the compiler flags. Only the body of `run_work()` and new worker functions and structs directly above it may change.
- **Touch only the files your task owns** (table in section 3 of `docs/phan-cong-5-dau-viec.md`). If another task's file needs a change, say so in the PR instead of editing it.
- **Do not invent or edit measurements.** Every number in `results/`, `docs/discussion.md` and the slides must come from a real run of `./matmul` on the recorded machine and VM configuration. Do not write `docs/predictions.md` from measured data.
- **Never** force-push, rewrite history on `main`, delete branches that belong to others, or commit the `matmul` binary.
- Before opening a PR that touches `matmul.c`, `make clean && make` must build without warnings, and `./matmul 65 4` must print `checksum=09284bcb8d0d3932`.
