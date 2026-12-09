Commit after completing each request, so you or the user can rollback if necessary, unless the user says otherwise.
Do not create or edit a README file unless the user asks.
Assume the base system TruDE is meant for is a minimal debian installation.
Always use `sh` for scripting instead of `bash`.
Never add tests to the repository. If you need to test your changes do it in a temporary way and don't commit scripts used for testing.
Never add reports, benchmarks, or any other temporary information to the repo, unless the user asks for it to be included.
MIGRATIONS.MD tracks temporary migration code kept for existing installations, such as checks that remove previously installed packages, obsolete files or services, or convert old settings. For each such change, record the code location, what it migrates, and which code can be removed once all users have updated. This is a retirement checklist for upgrade compatibility code, not a general upgrade guide or a list of new dependencies, features, or build instructions. Keep entries while the migration code exists; remove them when that code is retired. Permanent setup and ongoing compatibility behavior do not belong in this file.

## Visual design

Use the pure-black OLED dark palette across all system UI. Use `#000000` for the window, terminal, and bar background, `#1f1f22` for raised surfaces (`#141416`, `#1f1f22`, `#2b2b2f` for stepped surfaces), `#f0f0f2` for primary text, and `#8e8e96` for muted text. The accent is light orange `#ffbe6f`, with `#ffa348` for stronger hover states and `#000000` for text on the accent.
