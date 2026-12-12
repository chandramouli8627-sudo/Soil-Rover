# How we work

1. Get the latest version: `git switch main`, then `git pull`
2. Create a branch for your task: `git switch -c sensor-reading`
3. Make changes, then save them: `git add <files>` and `git commit -m "Add moisture sensor reading"`
4. Upload your branch: `git push -u origin sensor-reading`
5. Open a pull request on GitHub and ask a teammate to review it.
6. Merge into `main` after review.

## Rules

- Don't push directly to `main`.
- Keep each pull request to one task.
- Never commit passwords, Wi-Fi details or API keys.
