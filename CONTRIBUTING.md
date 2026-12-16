# Contributing to SIT

Bugs and feature requests go to the
[issue tracker](https://github.com/singularityos-lab/sit/issues). Security
issues are not filed there: report them privately through
[GitHub security advisories](https://github.com/singularityos-lab/sit/security/advisories/new).

## Bug reports

A report states the SIT version, the compositor, what was done, what was
expected and what happened instead. A crash report carries a backtrace with
debug symbols. A rendering report carries a screenshot.

## Building from source

SIT needs a C11 compiler, Python 3, Meson, Ninja and the libraries listed in
[`README.md`](./README.md).

```sh
$ meson setup _build
$ meson compile -C _build
$ meson test -C _build
```

## Pull requests

Fork the repository, work on a branch and open a pull request against
`main`. Each pull request is built and tested by CI and reviewed before it
is merged. Changes to public API, CSS or rendering come with a test or a
screenshot of the result.

## Commit messages

One imperative subject line, at most 72 characters, prefixed by its kind:

```plain
fix: keep the popover arrow inside the parent window
```

A body is added only when the reason for the change is not obvious from the
diff. A commit that closes an issue ends with `Closes #1234`.

## Device- and environment-specific code

Code that exists only because of a specific device, architecture, firmware or environment must be marked on the line above it:

```
DEVICE-FIX(<scope>): <what breaks without this>
```

- `<scope>` is one of: `arm64`, `x86_64`, `uno-q`, `jetson`, `msm`, `nvidia`, `intel`, `amd`, `no-tpm`, `vm`, `u-boot`, `uefi`. A new scope is added to this list in the same pull request that first uses it.
- The text states what fails on that device without the code, not what the code does.
- Use the comment syntax of the file's language.
- This covers driver names, hardware probes, architecture constants, firmware quirks, boot-chain differences and anything gated on a specific environment.
- A pull request that adds or changes such code without the marker is not merged.
- `git grep -n "DEVICE-FIX("` lists every marker in the repository.
