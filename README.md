# Tape Sort

External merge sort over a tape-device abstraction.

## Project Structure

```
.
├── config/
│   └── tape_config.txt      # Default runtime configuration
├── include/
│   ├── tape_interface.h     # ITape abstract interface
│   ├── tape_config.h        # TapeConfig struct + loader
│   ├── file_tape.h          # FileTape: file-backed ITape implementation
│   └── tape_sorter.h        # TapeSorter: external sort driver
├── src/
│   ├── file_tape.cpp
│   ├── tape_config.cpp
│   ├── tape_sorter.cpp
│   └── main.cpp             # CLI entry point
└── tests/
    └── test_tape_sort.cpp   # Functional tests
```

## Build

```bash
cmake -S . -B build
cmake --build build
```
## Run

```bash
./build/tape_sort <input_file> <output_file> [config_file]
```

- `input_file` — binary file of `int32_t` values
- `output_file` — sorted result, same format
- `config_file` — optional; defaults to `config/tape_config.txt`

## Example

```bash
# 1. Create input tape: 5, -3, 99, 0, 1
python3 -c "
import struct
data = [5, -3, 99, 0, 1]
with open('input.bin', 'wb') as f:
    f.write(struct.pack('<5i', *data))
"

# 2. Sort
./build/tape_sort input.bin output.bin config/tape_config.txt

# 3. Read result
python3 -c "
import struct
with open('output.bin', 'rb') as f:
    data = f.read()
print(list(struct.unpack(f'<{len(data)//4}i', data)))
"
# [-3, 0, 1, 5, 99]
```

## Tests

```bash
./build/tape_sort_tests
```

All tests use `assert` and exit 0 on success. The 13 test cases cover: empty input, single element, pre-sorted, reverse-sorted, all-same, negatives, `INT32_MIN`/`INT32_MAX`, exact/partial/multi-chunk scenarios, and large randomised input.

## Configuration

The config file uses `key=value` syntax; lines starting with `#` are ignored.

| Key                  | Default   | Description                                      |
|----------------------|-----------|--------------------------------------------------|
| `read_delay_ms`      | `0`       | Delay (ms) added after each cell read            |
| `write_delay_ms`     | `0`       | Delay (ms) added after each cell write           |
| `move_delay_ms`      | `0`       | Delay (ms) added per one-cell head movement      |
| `rewind_delay_ms`    | `0`       | Delay (ms) added per full rewind to start        |
| `memory_limit_bytes` | `1048576` | Maximum RAM used for in-memory sort buffer       |
| `tmp_dir`            | `tmp`     | Directory for temporary tape files               |

## Algorithm

The sorter implements a **balanced 2-way external merge sort** using four tape files.

### Phase 1 — Run generation

The input tape is read in chunks of `memory_limit_bytes / 4` elements (the maximum that fits in the configured RAM budget). Each chunk is sorted in memory with `std::sort` and written alternately to two temporary tapes (`tmp_a`, `tmp_b`), producing a list of sorted *runs* on each.

### Phase 2 — Merge passes

Pairs of runs (one from each source tape) are merged in a single sequential pass and written alternately to two destination tapes (`tmp_c`, `tmp_d`). After each pass the source and destination roles are swapped via a pointer swap — no data is moved. Passes repeat until exactly one run remains across both tapes.

Each pass doubles the run length, so the total number of passes is O(log(N/M)).

### Phase 3 — Copy to output

The single final sorted run is copied sequentially to the output tape.

