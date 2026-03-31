# obf

A lightweight command-line tool for XOR-based file obfuscation and de-obfuscation, especially suited for binary/executable files.

## Build

```sh
make          # standard build
make tiny     # size-optimized build (smaller binary, fewer protections)
make install  # install to /usr/local/bin
make uninstall
make clean
```

The default build uses `-Os -flto -s` for a small, stripped binary.

## Usage

```
obf [OPTIONS] input output

Options:
  -e, --encrypt    Obfuscate (encrypt) the input file
  -d, --decrypt    De-obfuscate (decrypt) the input file
  -k, --key KEY    Numeric key (unsigned int, 1–4294967295)
  -h, --help       Show help
```

## Examples

**Obfuscate a file with an explicit key:**
```sh
obf -e -k 12345 secret.bin secret.obf
# Success: Encrypted 'secret.bin' -> 'secret.obf' (key: 12345)
```

**Obfuscate using a time-based key (key omitted, printed on success):**
```sh
obf -e binary.exe binary.obf
# Success: Encrypted 'binary.exe' -> 'binary.obf' (key: 1711900042)
```

**De-obfuscate back to the original:**
```sh
obf -d -k 12345 secret.obf recovered.bin
# Success: Decrypted 'secret.obf' -> 'recovered.bin' (key: 12345)
```

**Obfuscate a text file:**
```sh
obf -e -k 99999 config.txt config.obf
obf -d -k 99999 config.obf config.txt
```

## Key Handling

- The key is a decimal unsigned integer in the range `1` to `4294967295`.
- If `-k` is omitted, the key defaults to `time(NULL)` at the moment of encryption. The key is printed on success — **save it**, or decryption is not possible.
- The same key must be used for both encryption and decryption.

## File Format

Obfuscated files begin with a 32-byte header:

| Field   | Size     | Description                      |
|---------|----------|----------------------------------|
| magic   | 4 bytes  | `0x5A4F4246` ("ZOFB")            |
| version | 4 bytes  | Format version (currently `1`)   |
| size    | 8 bytes  | Original file size in bytes      |
| salt    | 16 bytes | Random salt generated at encrypt |

The payload follows immediately after the header.

## Cipher

Each byte is XORed with two values applied in sequence:

1. A byte derived from the key: `(key >> (i % 24)) & 0xFF`
2. A byte from the random salt: `salt[i % 16]`

Decryption reverses the operations in reverse order. This is symmetric — the same XOR sequence undoes itself.

> **Note:** This is obfuscation, not cryptographically strong encryption. It is suitable for casual file hiding and binary obfuscation, not for protecting sensitive secrets.

## Limits

- Maximum input file size: **1 GB**
- The entire file is loaded into memory during processing.

## Version

Current version: `1.1.0`
