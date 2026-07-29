# Brilliant Hydration Privacy Policy

Last updated: July 29, 2026

Brilliant Hydration is designed to work without an account or developer-operated server.

## Data processed

The app processes daily water totals, daily targets, calendar dates, change timestamps, and local
sync versions needed to prevent duplicate or stale restores. It does not collect names, email
addresses, advertising identifiers, precise location, contacts, or unrelated health information.

## Local storage and backup

The Pebble app stores hydration data and settings on the watch. The Pebble phone runtime and optional
Android companion may keep up to 31 daily totals in private app storage so the watch can be restored
after reinstallation. Depending on the user's Android backup settings, Android may include the
companion's private database in an encrypted device backup.

Brilliant Hydration does not operate a cloud account, analytics service, advertising service, or
remote data server.

## Update checks

The Android companion checks the public Brilliant Hydration repository on GitHub for a newer
release at most once every 24 hours while the app is used. Users can also start a check manually.
The request contains the installed app version and standard network information required for an
HTTPS connection. It does not contain hydration data, watch data, device identifiers, or account
information.

Update checks are sent directly to GitHub, not to a Brilliant Hydration server, and are subject to
[GitHub's Privacy Statement](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement).

## Health Connect

Health Connect integration is optional and disabled until the user enables it. The Android companion
requests only hydration read and write permissions.

When enabled, Brilliant Hydration writes the daily water total to Health Connect. For recovery, it
reads only hydration records created by Brilliant Hydration itself. It does not read hydration from
other apps and does not request any other health category.

Health Connect stores and shares data according to the user's Health Connect settings and permissions.
Turning off synchronization in Brilliant Hydration stops future writes. Existing records remain under
the user's control in Health Connect, where they can be viewed or deleted.

## Data sharing

Brilliant Hydration does not sell personal data. It does not send hydration data to the developer or
to advertising or analytics companies. If the user enables Health Connect, Android makes the data
available only according to the permissions the user grants to health apps.

## Retention and deletion

The local recovery history is limited to the most recent 31 days. Removing the Pebble app clears its
watch storage. Removing the Android companion clears its local app storage, subject to Android's
system backup and restore behavior. Health Connect records can be deleted from Health Connect's data
management screen.

## User choices

Users can:

- use the Pebble app without Health Connect
- pause Health Connect synchronization in the companion
- revoke Health Connect permissions in Android settings
- inspect or delete synchronized records in Health Connect
- remove either app to clear its local storage

## Contact

Brilliant Hydration is developed by Lando Stock.

For privacy questions, support, or deletion requests, contact
[lando.stock@gmail.com](mailto:lando.stock@gmail.com).

Source code and public releases are available at
[github.com/landostock/brilliant-hydration](https://github.com/landostock/brilliant-hydration).
