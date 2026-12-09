# LSB Image Steganography

Hide a secret file inside a BMP image using C.

## 1. Overview

This project hides a secret file (such as a `.txt` or `.c` file) inside a 24-bit BMP image by replacing the least significant bit (LSB) of image bytes with the bits of the secret data. Changing only the LSB alters each colour value by at most 1, so the stego image is visually identical to the original. The same program can later extract the hidden file.

The sample run in this repository hides `secret.txt` inside `beautiful` and produces `stego`; decoding recovers `output_secret.txt`, which is byte-for-byte identical to the original secret.

## 2. Project Structure

| File | Purpose |
|------|---------|
| `main.c` | Entry point. Reads `argv`, selects encode (`-e`) or decode (`-d`). |
| `common.h` | Shared `Status` and `Opr_type` enums and the `MAGIC_STRING` (`"#*"`). |
| `encode.c` / `encode.h` | Argument validation, capacity check, header copy and all encoding routines. |
| `decode.c` / `decode.h` | Argument validation, magic-string check, extension, size and data decoding. |
| `beautiful.jpg` / `stego.jpg` | Preview of the original and stego images (the program itself needs `.bmp` files). |
| `secret.txt` / `output_secret.txt` | Sample secret input and the decoded output. |

## 3. Build and Run

### Compile

```bash
gcc -Wall -o a.out main.c encode.c decode.c
```

### Encode

```bash
./a.out -e <source.bmp> <secret_file> [output.bmp]

# example
./a.out -e beautiful.bmp secret.txt stego.bmp
```

If the output name is omitted, `stego.bmp` is used.

### Decode

```bash
./a.out -d <stego.bmp> [output_name]

# example
./a.out -d stego.bmp output_secret.txt
```

If the output name is omitted, `output_secret` is used. The extension stored in the image is appended automatically, so any extension you type is replaced by the original one (for example `.txt`).

> **Important:** the images must be real BMP files. JPEG is lossy and would destroy the hidden bits, which is why the `.jpg` files here are previews only. Convert first if needed, e.g. `convert beautiful.jpg beautiful.bmp`.

## 4. How It Works

### 4.1 Encoding

Each secret byte needs 8 image bytes (one bit per byte). A 32-bit integer needs 32 image bytes. Bits are written most-significant first.

| Step | Function | Description |
|------|----------|-------------|
| 1 | `validate_encode_args` | Checks that source/output end in `.bmp` and the secret file has an extension. |
| 2 | `open_files` / `check_capacity` | Opens files; ensures image bytes (width x height x 3) can hold the metadata plus secret x 8. |
| 3 | `copy_bmp_header` | Copies the 54-byte BMP header unchanged. |
| 4 | `encode_magic_string` | Hides `"#*"` so the decoder can tell the image is stego. |
| 5 | `encode_secret_file_extn` | Hides extension length (32 bits), then the extension characters. |
| 6 | `encode_secret_file_data` | Hides file size (32 bits), then every byte of the secret. |
| 7 | `copy_remaining_img_data` | Copies the rest of the pixels untouched. |

### 4.2 Hidden data layout

| Section | Size in file | Image bytes used |
|---------|--------------|------------------|
| BMP header (copied) | 54 bytes | 54 (not modified) |
| Magic string `"#*"` | 2 bytes | 16 |
| Extension size | 4 bytes | 32 |
| Extension (e.g. `.txt`) | N bytes | 8 x N |
| Secret file size | 4 bytes | 32 |
| Secret file data | M bytes | 8 x M |

### 4.3 Decoding

The decoder skips the 54-byte header, then reads the LSB of each byte in the same order: magic string (verified), extension size and extension, then file size and file data, which is written to the output file.

### 4.4 Core bit operations

```c
/* encode: clear LSB, then set it to the data bit */
buffer[i] = (buffer[i] & 0xFE) | ((data >> (7 - i)) & 1);

/* decode: collect LSBs back into a byte */
ch = (ch << 1) | (buffer[i] & 1);
```

## 5. Test Result

The code was compiled with gcc and a full round trip was run on a 1024 x 768 image (capacity about 2.36 million bits of payload room versus 28 bytes needed). Commands and output:

```console
$ ./a.out -e beautiful.bmp secret.txt stego.bmp
width = 1024
height = 768

$ ./a.out -d stego.bmp output_secret.txt
stego.bmp
output_secret.txt

$ cat output_secret.txt
Kattappa killed Bahubali !!
```

The decoded file matched `secret.txt` exactly (verified with `cmp`). The original and stego images are visually indistinguishable.

## 6. Real-Time Applications

- **Secure communication:** Send confidential messages inside an ordinary-looking image so that the existence of the message itself is not obvious, which is useful for journalists, activists and people in restrictive environments.
- **Military and intelligence:** Pass covert instructions or reports without attracting attention to the exchange.
- **Digital watermarking and copyright protection:** Embed an owner's ID or copyright notice in images, audio or video to prove ownership and trace unauthorized copies.
- **Banking and finance:** Hide authentication data, such as an OTP or account reference, inside images or documents for an extra layer of verification.
- **Healthcare:** Embed patient information inside medical images (X-ray, MRI, CT scan) so the record and the image always stay together and are harder to mix up or tamper with.
- **Data integrity and tamper detection:** Store checksums or signatures inside a file to detect whether it has been altered.
- **Digital forensics:** Investigators use the same techniques to detect and recover hidden data on suspect devices.
- **Cloud and metadata storage:** Keep small pieces of metadata or tags hidden within the media files they describe.
- **Secure voting and ID documents:** Hide verification data inside ID card photos or ballot images to help prevent forgery.
