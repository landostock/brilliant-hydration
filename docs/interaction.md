# Interaction

The main screen is the app. There are no menus in the MVP.

## Buttons

The app supports two button layouts.

### Correction-first

This is the default for new installs.

- `Up`: add configured drink amount, default `250 mL`.
- `Select`: open hydration statistics.
- `Select` long press: undo recent hydration changes for the current day, one step per long press.
- `Down`: subtract configured correction amount, default `50 mL`.
- Hold `Up` and `Down` together: reset today's total to `0 mL`.
- `Back`: close the app.

When a reminder prompt is visible in Correction-first mode, any right-side button accepts the
suggested drink amount so the prompt remains a fast one-click action.

### Classic

Classic preserves the original interaction model for existing users who prefer three add amounts.

- `Up`: add small drink amount.
- `Select`: add normal drink amount.
- `Down`: add large drink amount.
- `Up` long press: subtract small drink amount.
- `Select` long press: subtract normal drink amount.
- `Down` long press: subtract large drink amount.
- Hold `Up` and `Down` together: reset today's total to `0 mL`.
- Hold `Up` and `Select` together for about 0.7 seconds, then release: open hydration statistics.
- `Back`: close the app.

Each add action stores the new total immediately, shows the added amount, animates the water level for roughly 0.6 seconds, and plays gentle haptic feedback when enabled. While the bottom feedback label remains visible, every add and subtract action is combined into one net change. For example, `+250 mL` followed by `-50 mL` and another `-50 mL` becomes `+150 mL`. A balanced sequence displays `0 mL`, and the next action continues from there until the label disappears.

Subtract actions store the corrected total immediately, show the removed amount, and animate the water level downward.

Undo keeps up to 8 recent hydration changes for the current day. Each long press restores one exact
previous total and the previous last-drink timestamp, so smart reminders do not get delayed by an
accidental log that was immediately undone. The stack is cleared when the day changes.

Reset stores `0 mL` for the current day immediately and animates the water level downward.

## Main Display

The water level represents today's progress toward the configured target. Vessel side marks are
goal-relative guide marks, not generic quarters: the app chooses rounded intake steps such as
`100 mL`, `250 mL`, `500 mL`, or `1 L` so the marks feel tied to real drinking amounts. The chosen
step aims for two to four interior marks with enough vertical spacing, so low daily goals still get
useful guidance instead of an empty vessel.

By default, intake above the daily goal is rendered as a second darker water layer rising from the
bottom over the regular blue water. The setting can be turned off from the phone configuration. The
extra layer is capped at one additional goal so extreme totals remain visually controlled.

## Update Migration

Pebble persistent storage survives app updates, so the app can migrate users without requiring a
delete-and-reinstall cycle. Existing installs that do not yet have a stored button layout keep
Classic controls for safety and show a one-time update card on the watch. `Up` chooses the new
Correction-first layout, while `Down` keeps Classic controls. Once a choice is made or settings are
saved from the phone, the card is not shown again.

The phone configuration page exposes the same layouts. Old phone-side Clay settings do not send the
new layout keys until the user saves the updated configuration, so they cannot accidentally overwrite
a watch-side migration choice during a normal startup sync. When the one-time watch card is answered,
the chosen add amount, correction amount, and layout are sent back to PebbleKit JS so the phone-side
configuration stays aligned when the phone is reachable.

When the app is launched by Pebble Quick Launch, the guard belongs only to the launch button and its
already-running press/release cycle. Other buttons work immediately, and the launch button becomes
available as soon as it is released. A short 300 ms capture window exists only to identify a
carried-over raw button-down event; it is not a global input delay. Raw button-release handlers,
including Back, ignore releases that did not have a matching press inside the app.

## Statistics

Statistics retain 31 completed days locally, including the target that applied on each day. The
current day is added live without waiting for midnight. Days skipped while the app is closed are
backfilled with zero intake and the target that remained configured during that time.

Every calendar day in the selected range participates in the calculation. A day without a drink
entry therefore counts as `0 mL`; it is never omitted from the average or goal-hit denominator. If
a day predates target-aware history, the earliest known target continues backward so the goal line
remains complete.

The statistics window opens on the rolling 7-day view. `Up` selects 7 days, `Down` selects 30 days,
and `Back` returns to hydration tracking. `Select` enters day focus on today; each additional press
moves one available day left and wraps back to today after the oldest day. Holding `Select` repeats
the same movement quickly. Leading `0 mL` days before the first visible intake are skipped so new or
returning users do not have to step through empty history; `0 mL` days after visible intake remain
available because they represent real gaps. The focus header shows the selected day in a compact
locale-aware date format plus that day's intake, with a very short haptic tick on each real move.
The selected day gets a small bright dot below the chart; no day marker is shown in the normal
statistics mode. `Back` exits day focus before leaving the statistics window. Bars show intake,
while the clean stepped line shows the target without a marker on every day. The header summarizes
average daily intake and goals met across every calendar day in the selected range. The top-left
value is shown in liters with up to two decimal places.

The chart grid uses rounded liter-based volume steps rather than arbitrary equal divisions. Dotted
minor lines can appear every 0.5 L, 1 L, or another calm interval, while labels are only drawn on
selected major values such as `1 L` and `2 L`. The label column is intentionally narrow, centered, and
quiet so the numbers keep equal breathing room between the chart and the screen edge. If a single
very large entry would flatten the rest of the chart, the scale is based on the target and the next
largest normal value; the outlier simply reaches the top without an additional marker.

## Smart Reminders

The target is distributed over the configured active part of the day. The next reminder is
calculated from the current total, standard glass size, chosen style, most recent drink, and
most recent reminder. Reaching the target moves the next check to the following day.

When a reminder launches the app, the screen shows a localized water-break heading, the time since
the first unanswered reminder, and the normal button amount. By default the app remains open instead
of disappearing after a few seconds. Any right button records the suggested amount immediately.
That positive drink entry completes the reminder, cancels every automatic close timer, and leaves
the normal tracking screen open so the result and animation can be seen. `Back` is the only action
that closes an attended reminder session.

`Back` closes the app without pretending that the reminder was completed. The open reminder remains
stored across app launches and watch restarts. Opening Brilliant Hydration again restores the
water-break heading and elapsed time, while the app launcher glance shows a compact localized
water-break status until a drink is logged, the goal is reached, or the active reminder window ends.
Subtracting, resetting, or undoing an entry does not complete a reminder.

The default follow-up policy adds one more haptic reminder after 30 minutes if no drink was logged.
This follows a deliberately restrained default: persistent visual status carries the task, while a
single later nudge catches reminders missed during focused work. The phone settings expose a
dedicated follow-up area with three policies:

- `Normal rhythm only`: no additional nudge between the regular adaptive reminders.
- `One follow-up`: one extra nudge after a configurable 10, 15, 30, 45, or 60 minutes.
- `Keep following up`: two to four extra nudges at the selected interval.

Follow-up haptics can become progressively more noticeable, and both escalation and keeping an
unattended reminder open can be disabled independently. Turning off the visible-reminder option
restores a brief 15-second unattended reminder screen without losing the pending status. Logging a
drink always cancels that timeout and leaves the normal app open.

Only one wakeup is scheduled at a time, so changing settings or logging a drink replaces stale
follow-ups rather than stacking alarms. Missed wakeups are not replayed. Quiet Time suppresses
haptics and the visible prompt; a wakeup that discovers Quiet Time returns immediately and does not
start a chain of silent follow-ups.
