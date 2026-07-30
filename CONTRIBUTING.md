# Contributing to Brilliant Hydration

Thank you for helping improve Brilliant Hydration.

## Start with an issue

Please do not open an unsolicited pull request. Start with the
[issue chooser](https://github.com/landostock/brilliant-hydration/issues/new/choose):

- use **Bug report** for reproducible incorrect behavior
- use **Feature request** for product and usability ideas
- use **Question or support** for installation, settings, backup, or synchronization help

This keeps design decisions, Pebble constraints, data compatibility, and the Android companion in
one discussion before implementation begins. External pull requests without an explicit maintainer
invitation are closed automatically.

When an external contribution has been agreed in an issue, a maintainer can mark its pull request
as `maintainer-approved`. This is the only exception to the automatic closure rule.

## Invited changes

When a maintainer explicitly requests a pull request:

1. Link the agreed issue.
2. Keep the change focused on the requested behavior.
3. Preserve the Pebble UUID, Android package name, signing identity, and stored-data contracts.
4. Build every affected app and run the available tests and lint checks.
5. Do not include personal hydration data, credentials, keystores, or generated build artifacts.

## Security

Do not report security vulnerabilities in a public issue or pull request. Follow
[SECURITY.md](SECURITY.md) to report them privately.
