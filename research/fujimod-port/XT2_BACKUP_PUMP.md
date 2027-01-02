# X-T2 4.41 two-pass backup, stalled SD requests

2 January 2027. Experimental host test and portable C component. No boot image
is included. This is not a camera installation procedure.

An interrupted run produced a partial first file with 98 complete 32 KiB
blocks and allocation for 99 blocks. The readable prefix matched the update.
The second file was absent. One extra cluster is consistent with an interrupted
append. It cannot identify a bad card, capacity limit or underlying cause.

The [Xt2+ source](https://github.com/henrikx/fujifilm-x-t2-cfw/blob/helper-v0.6-beta/sdstart/program.c)
does both passes from one UI call. Its independent indicator also flashes red
when 30 seconds pass without progress. In the upstream ARM test model, stopping
the SD reply on request 99 left the UI call pending. Returning a read or file
error after block 98 led to the same blinking red lamp but returned control.
These were injected faults. The model does not exercise a physical SD controller.

## What the component changes

The caller polls once per event. Each call issues at most one asynchronous
filesystem request. A fresh file stays open across 2048 transfers of 32 KiB.
Two successful closes are required. Separate results cover read failure,
short transfer, file error, existing file, cancellation and missing reply.
A timed-out request retains the buffer. A late reply can only lead to cleanup.
No further data is submitted. The deadline uses unsigned millisecond subtraction.

Use one owner, zero-initialized state, exclusive control of the paths and
one completion per request. A successful probe means a file already exists.
Only status 6 means absent in this interface. The transport must prevent
replacement of existing files. A write acknowledgment does not prove durability.
COPIED requires independent readback and validation of both files before use.

## Test

From the repository root, build in a temporary directory.

```sh
out=$(mktemp -d)
cc -std=c11 -O2 -Wall -Wextra -Werror -pedantic tools/backup/test_pump.c -o "$out/check"
"$out/check"
```

The test uses counters and simulated replies. It exercises two full passes,
timer wrap, late success after cancellation or timeout, a missing reply, short
writes, failed opens, invalid handles, a read failure and failed close. No
firmware, photos or card contents are required.

The [Xt2+ measurement logger](https://github.com/henrikx/fujifilm-x-t2-cfw/blob/helper-v0.6-beta/measure/card_log.c)
is the reference for the callback approach. An isolated ARM test of the
component with a local adapter and simulated services passed eight cases.
Hardware scheduling, shutdown, blocked submission or source reads, repeated
writes to one open file on a real camera and SD durability remain unverified.
The component cannot cancel an outstanding device operation or recover a
stuck driver. Never treat a timeout as permission to remove power.

Original work prepared with OpenAI Codex. The two C files are released under
[GPL version 2 only](https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
