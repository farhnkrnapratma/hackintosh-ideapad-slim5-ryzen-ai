# Contributing

Everyone taking part in this project follows the [Code of Conduct](CODE_OF_CONDUCT.md).

## Setup

You need Linux, [Bun](https://bun.sh) and the build dependencies listed by `make deps-check`. [Nix](https://nixos.org) provides them with `nix develop`.

```sh
bun install       # commitlint and the git hooks
make deps-check   # or: run deps
```

## Build and test

Tasks live in the `Makefile`; `run.toml` wraps them for [`run`](https://github.com/farhnkrnapratma/easyutils) (`run --list`).

```sh
make check        # driver and kext tests, reuse lint, and ocvalidate on a built config
make image        # the EFI image (make help lists the other targets)
make usb DEV=/dev/sdX   # writes to a device: check DEV twice
```

The layout is described in [Repository layout](docs/03-reference/07-repository-layout.md). Driver code ported from Linux stays under its original license (GPL-2.0-or-later, see `REUSE.toml`).

## Submitting changes

- Branch from `develop` as `feature/<name>` or `bugfix/<name>`. The repository uses [git-flow-next](https://git-flow.sh/), and `main` only receives releases and hotfixes.
- Releases are tagged `vX.Y.Z[-alpha|beta|rc.YYYYMMDD.N]` ([SemVer 2.0.0](https://semver.org/spec/v2.0.0.html); `YYYYMMDD` is the tag's day in Asia/Jakarta and `N` starts at 1 each day) with a signed annotated tag (`git tag -s`) on `main`, one step after the previous release. A final release must also fall on a later day (Asia/Jakarta) than the previous release, unless the tag message starts with `hotfix:` and the merge names the `hotfix/` branch. Each version needs a dated section in `CHANGELOG.md`. The `pre-push` hook runs the release gate on every `v*` tag you push; run it by hand with `run release v0.1.0-alpha.20270104.1`.
- Write commit messages in the [Conventional Commits](https://www.conventionalcommits.org) format and sign them off with `git commit -s`. The `commit-msg` hook checks both. The `pre-commit` hook blocks a commit whose staged files contain a verified secret, when [TruffleHog](https://github.com/trufflesecurity/trufflehog) is installed.
- Keep `make check` passing.

## Reporting security issues

Do not open a public issue for a vulnerability. See [SECURITY.md](SECURITY.md).
