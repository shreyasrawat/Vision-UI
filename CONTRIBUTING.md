# Contributing

Contributions from students and mentors at any experience level are welcome.

## Report a bug or ask for a feature

Open an issue and pick a template. For bugs, include what you did, what happened, what you
expected, and your PROS version.

## Make a change

1. Fork the repository and create a branch from `main`.
2. Keep the change focused on one thing.
3. Build with `pros make`. It should finish with no new errors or warnings.
4. Test on a Brain if the change affects the screen or robot. If you could not, say so in
   the pull request.
5. Open a pull request.

## Guidelines

- Match the style around you: tabs for indentation, `camelCase` functions and variables,
  `PascalCase` types.
- Comments should explain why, in plain language.
- Keep your own ports and tuning values out of pull requests.
- Do not change how the UI looks without discussing it in an issue first. Include a
  screenshot or photo for any visible change.
- Do not edit `include/pros`, `include/liblvgl`, `include/lemlib`, `include/fmt` or
  `firmware/`. These are third-party files managed by PROS.
- Avoid new dependencies unless an issue has agreed on them.

[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) explains how the code fits together.

The project has no license yet (see [docs/maintaining.md](docs/maintaining.md)). By opening
a pull request you agree that your contribution may be released under the license the
maintainers choose.
