# LiveArea queue smoke test

PKGj has two layers of download queueing:

1. **LiveArea / shell queue** — `pkgi_start_bgdl()` hands a job to the Vita
   shell (`ux0:bgdl/t/`). The shell refuses a new job while another one is
   pending.
2. **PKGj wait queue** — when the shell is busy, PKGj parks the install in
   `<config folder>/bgdl_queue.txt` and retries it from the main loop.

The config folder is resolved by `pkgi_get_config_folder()` in this order:
`ur0:pkgj`, `ux0:pkgj`, `ur0:pkgi`, `ux0:pkgi` (first one containing
`config.txt`), defaulting to `ux0:pkgj`.

Reference device for the on-device checks: PS Vita firmware 3.74 (HENkaku/Enso,
NoNpDrm). Firmware 3.65 or lower requires iTLS-Enso for HTTPS.

## 1. Host smoke test (always runnable)

The version comparison lives in `src/version.hpp` and the LiveArea queue
parser/serialiser in `src/bgdlqueue.hpp` (included by `src/pkgi.cpp`). The host
test exercises both real headers without VitaSDK:

```bash
tests/run_smoke.sh
```

Expected lines:

```
version.hpp tests: OK
...
all queue smoke checks passed
```

The version test checks tag parsing (`v` prefix, whitespace, numeric core,
pre-release suffixes) and that a `0.61-test1` build is not offered older
stable releases. The queue test checks the on-disk tab-separated format,
round-trip fidelity, duplicate suppression by content id, and skipping of
malformed/incomplete lines.

## 2. On-device checklist (manual, needs a Vita)

1. Install the test build (`PKGJ00099`, safe alongside `PKGJ00000`) and open
   PKGj with the log file enabled (`<config folder>/log.txt`).
2. Mark three games with **SELECT**, clear with **START**, mark two again and
   press **OK**. Both should be queued in LiveArea; the summary dialog should
   report `2 install(s) queued in LiveArea`.
3. While one background download is still pending, mark another game and press
   **OK**. Expected: a dialog explains that the LiveArea queue is busy and the
   install is waiting; `<config folder>/bgdl_queue.txt` contains one tab-
   separated line (`type`, `content`, `name`, `url`, `zrif`).
4. Let the active LiveArea download finish (keep PKGj open or restart it).
   Expected: PKGj logs `queued in LiveArea from the PKGj queue`, removes the
   line from `bgdl_queue.txt`, and the item appears in LiveArea.
5. Re-queue an item already present in `bgdl_queue.txt`: it must not be
   duplicated.
6. Check `log.txt` for `batch install: N queued in LiveArea, M parked in the
   PKGj queue, K rejected` and for any `bgdl queue: ignoring ...` warnings.
