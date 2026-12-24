# Download the recovery image

Download macOS recovery on its own, resume it when it stalls, or get another macOS version. Use this when `make image` is slow or keeps failing at the download.

## Prerequisites

- `aria2c` (recommended), `wget` or `curl` ([Prepare the Linux host](01-prepare-the-linux-host.md)).

## Steps

1. **Run the downloader.** It asks Apple's recovery server for the image URL and token, then downloads `BaseSystem.dmg` (about 916 MB) and `BaseSystem.chunklist` into `build/out/com.apple.recovery.boot/`:

   ```bash
   scripts/download-recovery.sh                 # aria2c, 16 connections
   ```

2. **If it stops, run it again.** Each run resumes where the last one ended. aria2c is restarted in a loop until the file is complete.

3. **Check the result.** The script verifies the image against the chunklist (SHA-256 of every chunk) and deletes a bad image. On success it writes a `.complete` marker, so `make image` skips the download from then on.

## Choose the downloader and connections

```bash
DL=wget scripts/download-recovery.sh         # wget, one connection, resumable
DL=curl scripts/download-recovery.sh         # curl, one connection, resumable
CONN=8 scripts/download-recovery.sh          # fewer aria2 connections
```

## Get another macOS version

The board ID decides which macOS Apple returns. Pass another one from OpenCorePkg's `recovery_urls.txt`. For example, Sequoia:

```bash
MACOS_BOARD=Mac-7BA5B2D9E42DDD94 MACOS_OS=default scripts/download-recovery.sh
```

Apple always returns its current release for that version. You cannot pick a point release such as 26.6.2.

## Why a separate downloader

OpenCore's `macrecovery.py` stalled after 8 to 11 MB on every attempt here and cannot resume. Apple's CDN (`oscdn.apple.com`) serves these files over plain HTTP only, needs an `AssetToken` cookie and the `InternetRecovery/1.0` user agent (a plain `curl` gets 403), and throttles single connections. Range requests work with the token, so the script reuses `macrecovery.py` only to get the URL and token, and lets a real download tool fetch the file with many connections and resume.

## Troubleshooting

- **aria2 exits with error code 5:** its `--lowest-speed-limit` aborts the whole download when the overall speed dips. The script restarts it automatically; nothing is lost.
- **403 Forbidden:** the token has expired. Run the script again; it asks Apple for a new one.
- **Very slow:** some CDN edges are slow from some networks. More connections (the default 16) usually help; a single connection is throttled.

## See also

- [Write the USB](03-write-the-usb.md)

---

← [Prepare the Linux host](01-prepare-the-linux-host.md) · [Index](../README.md) · [Write the USB](03-write-the-usb.md) →
