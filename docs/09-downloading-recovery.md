# 9. Downloading the recovery image

[← Previous: Porting drivers](08-porting-drivers.md) · [Index](../README.md) · [Next: Building the USB →](10-building-the-usb.md)

The USB needs macOS recovery: `BaseSystem.dmg` (about 916 MB) and `BaseSystem.chunklist`. On a Mac you'd use `createinstallmedia`. On Linux, Apple's recovery server is the only practical source.

## What to ask for

OpenCore's `macrecovery.py` talks to Apple's recovery server the way a real Mac does. The board ID decides which macOS you get. For Tahoe, from OpenCorePkg's `recovery_urls.txt`:

```bash
python3 macrecovery.py -b Mac-CFF7D910A743CAAF -m 00000000000000000 -os latest download
```

When this was done, the server returned product `140-93589`, which booted as Darwin 25.6.0 (Tahoe 26.6.x). You always get Apple's current Tahoe recovery. There's no way to pick a specific point release such as 26.6.2.

## The problem: Apple's CDN kept stalling

Running `macrecovery.py download` as-is failed every time on this connection. The image comes from `oscdn.apple.com` (Akamai) over plain HTTP, and the transfer froze after 8 to 11 MB and never recovered. `macrecovery.py` can't resume, so each retry started from zero.

What was learned while debugging:

- **HTTPS isn't offered** on that host for these files.
- **A plain `curl` gets 403.** The server wants a cookie, `AssetToken=<token>`, plus the `InternetRecovery/1.0` user agent. The token comes from the same server request that returns the URL.
- **Range requests work** with the token, so downloads can be resumed and split.
- **Some Akamai edges were dead slow from this network**, while another IP worked at ~165 KB/s. A single connection was throttled. Many connections together reached 0.5 to 1.7 MB/s.

## The fix: a separate downloader

[`scripts/download-recovery.sh`](../scripts/download-recovery.sh) splits the job:

1. [`recovery_info.py`](../scripts/recovery_info.py) imports `macrecovery.py` and only asks Apple for the image URLs and tokens.
2. A real download tool fetches the files with the cookie and user agent:
   - **aria2c** (default): 16 parallel connections, retries forever, resumable through its `.aria2` control file.
   - **wget** or **curl**: single connection with resume, as fallbacks.
3. The result is checked against the chunklist (SHA-256 of every chunk), using `macrecovery.py`'s own `verify_image`. A bad image is deleted.
4. Success is marked with a `.complete` file, so later builds skip the download.

```bash
./download-recovery.sh                 # aria2c
DL=wget ./download-recovery.sh         # wget
CONN=8 ./download-recovery.sh          # fewer aria2 connections
```

### An aria2 gotcha

`--lowest-speed-limit` doesn't just drop a slow connection. When the overall speed dips below it, aria2 **aborts the whole download** with error code 5. The first run died at 10% because of that. The script now loops aria2c until it finishes. Each restart resumes from the control file, so nothing is lost. The final run restarted four times and finished in about 30 minutes.

## Other macOS versions

Same script, different board ID (see `recovery_urls.txt` in OpenCorePkg). For example, Sequoia:

```bash
MACOS_BOARD=Mac-7BA5B2D9E42DDD94 MACOS_OS=default ./download-recovery.sh
```

Sequoia has wider hardware support than Tahoe. It doesn't help this laptop's specific problems (Realtek Wi-Fi, AMD iGPU), though.
