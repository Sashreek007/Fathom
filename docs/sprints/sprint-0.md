# Sprint 0: set up the project

**Goal:** an empty project that builds, tests and checks itself on every push.

## Plan

| Story | Done when |
|---|---|
| SAS-70 Linux dev container | A hello-world program builds and runs inside it |
| SAS-71 Layered folders and CMake | `cmake --build` builds every layer's empty library |
| SAS-72 GoogleTest | `ctest` runs a placeholder test and it passes |
| SAS-74 First unit test | It passes in CI under every sanitizer |
| SAS-73 CI | The first test passes in every sanitizer build |
| SAS-75 Review and retro | The demo ran and the notes are written |

## Branches

Each story has its own branch and a pull request into `sprint-0`. After the sprint review, `sprint-0` is merged into `main`. Nothing is committed to `main` directly.

## Daily check-in

**Tue 22 Dec.** Planned the sprint, built the Linux container, set up the layered folders and CMake, added GoogleTest, wrote the first tests, then set up CI. Next: the sprint review and retro. The sprint was planned for 21 December, so it's running a day late.

## Retro

- **Went well:** the first C++ test got written, and the checks caught the bugs we planted on purpose.
- **Didn't go well:** the CMake step had too much new material at once, and the sprint finished a day late.
- **One change for Sprint 1:** say what's about to be built first, then build one small piece at a time.
