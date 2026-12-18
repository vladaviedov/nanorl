# Changelog

## 2.0.5

**Bug fixes**:

- Make smart terminal check checks the correct array
- Fix division by zero errors when kernel's window size is empty
- Fix invalid copy at the edge of the read buffer
- Fix character duplication on dumb terminals
- Fix segfaults when reading from short terminfo entries
- Explicitly set `VMIN` and `VTIME` on initialization
- Add CPR buffer timeout
- Fix potential CPR buffer overflow
- Downgrade to dumb mode on failed CPR
- Clear buffers first during deinit (currently still insecure)

## 2.0.4

**Bug fixes**:

- Fix *c-utils* breaking during dynamic linking
- Remove mention of a different project in man page

## 2.0.3

**Bug fixes**:

- Empty buffer no longer overwrites interrupt condition
- Most common terminfo path is processed first

## 2.0.2

- *meta*: Write a proper `make install` task
- *meta*: Add a simple man page
- *meta*: Disable asserts in release builds

## 2.0.1

**Bug fixes**:

- Fixed buffer underflow during cursor position requests on hardware terminals
- Removed unused terminfo entries and variables

## 2.0.0

- *meta*: Split from c-utils
- *meta*: Complete refactor
- Example code!

**Breaking API changes**:

- `NRL_LIB_VER` macro changed to `char *nrl_version`
- Changed `nrl_error` enum values
- Changed `nrl_echo_mode` enum values
- `nrl_opts` replaced with `nrl_config`
- Changed `nanorl` function signature
- Removed `nanorl_fd` and `nanorl_opts` (not needed with new config system)
- Removed option to provide echo replacement character

**New features**:

- Expanded configuration: file descriptors, smkx skip
- Provide `nrl_readline` / `readline` function signature matching GNU readline
- Input preloading (editing)
- Unicode conversion
- Custom escape sequence handler API
- Terminal resize concious multi-line input support

**Bug fixes**:

- Added workaround for xterm's backspace problem
- Fixed input misalignment for non-ASCII characters (from unicode support)

## 1.2.2

**Bug fixes**:

- Corrected typo in xterm fastload fragment
- Fixed segmentation faults with unsupported terminal capabilities

## 1.2.1

**Bug fixes**:

- Fixed escape key problems
- Handle end-of-file (Ctrl+D) correctly

## 1.2r

- *c-utils/meta*: Re-tag with build system updates
- *c-utils/meta*: No debug builds prior to this version

## 1.2

**New features**:

- Support deleting with the 'Delete' key
- More database paths (FreeBSD, NetBSD)

**Bug fixes**:

- `DEBIAN_DIRS` is now used in the code correctly

## 1.1

**New features**:

- Rework of input acquisition
- Unused escape sequences are printed in a readable format
- Improved support for non-tty input

**Bug Fixes**:

- Pasted text is now processed

## 1.0

- Initial release
