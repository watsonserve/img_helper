This lib can read:
- exif meta data
- png jpeg raw webp heif livp

## Build

Install the C++ dependencies from the repository manifest, then build:

```sh
./cpp/configure
make -C cpp
```

`configure` uses `vcpkg` from `PATH`, or `$VCPKG_ROOT/vcpkg` when
`VCPKG_ROOT` is set. Dependencies are installed in
`vcpkg_installed/<triplet>` by default. Override `VCPKG_INSTALLED_DIR` or
`VCPKG_TRIPLET` when using an existing vcpkg installation. Extra vcpkg
options, such as `--overlay-ports=...`, can be passed after the script name.
