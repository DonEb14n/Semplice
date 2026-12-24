# Security policy

## Supported versions

Only the newest release of Semplice receives fixes.

## Reporting a vulnerability

Please do not open a public issue for a security problem. Use **Report a vulnerability** on the repository's "Security" tab (GitHub private vulnerability reporting).

Tell us what you found, how to reproduce it and which version you used. You will get an answer as soon as the maintainer can; please give a reasonable time for a fix before telling others.

## What is in scope

Semplice works offline and has no accounts. It opens one network connection: once a day it asks the GitHub API for the latest release (only to tell the user that a newer version exists; the link it offers must lead to github.com, and nothing is downloaded or run). The optional Discord status talks to the Discord app of the same computer through a local pipe. The interesting places are the files it reads: music files and their tags, pictures, and `.smpl` share packages from other people.
