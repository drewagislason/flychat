# README.md for flychat

v1.01, ported to flylibc

flychat is an encrypted a text chat and server. The "fly" is a geek reference to FireFly, a space
western TV show.

See docs/flychat.md

## Building

flychat depends on flylibc (<https://github.com/drewagislason/flylibc>), which must be cloned in
the same folder as flychat:

```
projects/
  flychat/
  flylibc/
```

Build with make (builds `src/flychat` and `src/flyserver`):

```
$ cd flychat/src
$ make
```

or with [flymake](https://github.com/drewagislason/flymake), which uses `flymake.toml`:

```
$ cd flychat
$ flymake
```
