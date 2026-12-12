# Working on EQ2Emu

## Build and validation

From the root in Linux or Ubuntu WSL2, follow [dependency setup](docs/build-dependencies.md).
Use separate build directories for different generators. With packages
already discoverable, run the checks appropriate to the change.

```bash
cmake --preset debug -DBUILD_TESTING=ON
cmake --build --preset debug --target Login WorldServer eq2emu_tests packet_tests -j3
ctest --test-dir build/debug --output-on-failure --no-tests=error
git diff --check
```

Repeat with the release preset and build/release for shared code, build
or configuration changes. For an explicit Catch2 prefix or a test-only
build, follow the [offline test guide](tests/README.md). Ordinary server
builds default to testing off. Run [relevant analysis](docs/static-analysis.md)
using the compilation database from the matching checkout. Report tool
versions, checks run, failures, skipped checks and any runtime limitations.
Do not infer gameplay compatibility from a successful build.

## Scope and conventions

- Keep C++17, local tab indentation in C++ and existing file style.
  Avoid broad reformatting or unrelated changes. Keep patches focused.
- Check both LOGIN and WORLD paths in shared code. Preserve client
  versions, packet layouts, Lua contracts, database schemas and gameplay
  unless the task explicitly changes them. Add focused regression tests.
- Distinguish first-party files from generated sources and bundled
  dependencies. Review diagnostics before applying fixes.
- Inspect Git status before edits and before committing. Preserve local
  changes and review staged paths. Keep build outputs, credentials,
  client files, logs, maps and mutable server content out of commits.
- Use disposable fixtures for integration work. Never point test
  processes at live services. The [startup notes](tests/integration/startup.md)
  explain what can be checked offline. Installation and content scripts
  may change the system or overwrite local runtime files.
