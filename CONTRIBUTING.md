# Contributing to Semplice

Thank you for wanting to help.

## Reporting a problem

Open an issue with the "Bug report" form. Say what you did, what you expected and what happened. The version is at the bottom of the Settings page; the log is in the folder that Settings -> Logs folder opens (look through it before you attach it: it contains file names from your library).

## Suggesting a feature

Open an issue with the "Feature request" form. Semplice is deliberately offline and keeps its own library; ideas that fit that are the most likely to be taken.

## Translations

The texts are in `translations/` (see `docs/TRANSLATIONS.md`). Chinese and Japanese are marked "Beta": corrections from native speakers are very welcome.

## Sending code

1. Open an issue first for anything bigger than a small fix, so no work is wasted.
2. Build and test (see `README.md`): `cmake --preset windows-mingw-release`, `cmake --build --preset windows-mingw-release`, `ctest --preset windows-mingw-release --output-on-failure`.
3. Follow the rules of the code base: layers `qml -> ui -> platform -> core`; only the storage service touches library files; user-visible texts go through `tr()` / `qsTr()`; colours and sizes come from the `Theme` tokens; new logic in `core` comes with tests. `docs/SPEC.md` and `docs/TECH_DESIGN.md` explain the design.
4. Keep a pull request to one topic and describe what you changed and how you checked it.

By sending a contribution you confirm that you wrote it (or have the right to send it) and you allow the author of Semplice to use, change and distribute it as part of Semplice under the project's license.
