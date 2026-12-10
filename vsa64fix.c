/* VSA-100 Windows 9x miniVDD framebuffer mapping patcher.
 * Builds with Open Watcom (Windows 98) or a C99 compiler.
 * No driver code is executed; all inspection is offline.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
#ifndef S_IREAD
#define S_IREAD S_IRUSR
#define S_IWRITE S_IWUSR
#endif
#ifndef O_BINARY
#define O_BINARY 0
#endif

static unsigned char *image;
static size_t length;
static uint32_t header, pages, page_size, page_map, page_table;
static uint32_t records, data_pages, objects, object_count;
static uint32_t patch_at, ram_offset;
static unsigned char device_local;
static int already;

static void fail(const char *message)
{
    fprintf(stderr, "ERROR: %s\n", message);
    exit(1);
}

static int fits(size_t offset, size_t count)
{
    return offset <= length && count <= length - offset;
}

static uint32_t get32(size_t offset)
{
    if (!fits(offset, 4)) fail("Truncated input.");
    return (uint32_t)image[offset] | ((uint32_t)image[offset + 1] << 8)
        | ((uint32_t)image[offset + 2] << 16)
        | ((uint32_t)image[offset + 3] << 24);
}

static void put32(size_t offset, uint32_t value)
{
    unsigned int i;
    if (!fits(offset, 4)) fail("Invalid write offset.");
    for (i = 0; i < 4; ++i) image[offset + i] = (unsigned char)(value >> (8 * i));
}

static int bytes(size_t offset, const unsigned char *pattern, size_t count)
{
    return fits(offset, count) && memcmp(image + offset, pattern, count) == 0;
}

static uint32_t relative(uint32_t offset)
{
    if (offset > length || header > length - offset) fail("Invalid LE offset.");
    return header + offset;
}

static uint32_t page_file(uint32_t page)
{
    uint32_t entry, physical;
    if (page >= pages) fail("Invalid LE page.");
    entry = page_map + page * 4;
    physical = ((uint32_t)image[entry] << 16)
        | ((uint32_t)image[entry + 1] << 8) | image[entry + 2];
    if (!physical || image[entry + 3] != 0) fail("Unsupported LE page encoding.");
    if (physical - 1 > (length - data_pages) / page_size)
        fail("LE physical page outside file.");
    return data_pages + (physical - 1) * page_size;
}

static int executable(uint32_t offset, uint32_t count)
{
    uint32_t object, first, n, p, start;
    for (object = 0; object < object_count; ++object) {
        start = objects + object * 24;
        if (!(get32(start + 8) & 4)) continue;
        first = get32(start + 12);
        n = get32(start + 16);
        if (!first || first - 1 > pages || n > pages - (first - 1))
            fail("Invalid object page range.");
        for (p = first - 1; p < first - 1 + n; ++p) {
            uint32_t f = page_file(p);
            if (offset >= f && offset - f < page_size) {
                uint32_t covered = page_size - (offset - f);
                while (covered < count && ++p < first - 1 + n) {
                    if (page_file(p) != offset + covered) return 0;
                    covered += page_size;
                }
                return covered >= count;
            }
        }
    }
    return 0;
}

static void read_le(void)
{
    uint32_t i, previous = 0, current;
    if (!fits(0, 64) || image[0] != 'M' || image[1] != 'Z') fail("Not an MZ/LE driver.");
    header = get32(0x3c);
    if (!fits(header, 0xb0) || image[header] != 'L' || image[header + 1] != 'E'
        || image[header + 2] || image[header + 3]) fail("Not a supported LE driver.");
    pages = get32(header + 0x14);
    page_size = get32(header + 0x28);
    objects = relative(get32(header + 0x40));
    object_count = get32(header + 0x44);
    page_map = relative(get32(header + 0x48));
    page_table = relative(get32(header + 0x68));
    records = relative(get32(header + 0x6c));
    data_pages = get32(header + 0x80);
    if (!pages || pages > 65536 || page_size != 512 || !object_count
        || object_count > 256 || !fits(objects, object_count * 24)
        || !fits(page_map, pages * 4) || !fits(page_table, (pages + 1) * 4)
        || data_pages > length || records < page_table + (pages + 1) * 4
        || records > data_pages) fail("Unsupported or malformed LE layout.");
    for (i = 0; i <= pages; ++i) {
        current = get32(page_table + i * 4);
        if ((!i && current) || current < previous || current > data_pages - records)
            fail("Invalid fixup page offsets.");
        previous = current;
    }
}

static void replacement(unsigned char out[35])
{
    static const unsigned char code[35] = {
        0x59, 0x59,                         /* discard the two call arguments */
        0x8b, 0x55, 0xf8,                   /* edx = actual PDEVTABLE */
        0x83, 0x7d, 0xd4, 0x01,             /* nChips <= 1? */
        0x77, 0x10,
        0x83, 0xba, 0xd4, 0, 0, 0, 0x40,   /* MemSizeInMB == 64? */
        0x75, 0x09,
        0xb8, 0, 0, 0, 0x08,               /* map 128 MiB */
        0xeb, 0x02,
        0xd1, 0xe8,                         /* retain multi-chip halving */
        0x89, 0x45, 0xfc,                   /* mapSize = eax */
        0x8b, 0x55, 0xf8                    /* retain original bypass target */
    };
    memcpy(out, code, 35);
    out[4] = device_local;
    out[13] = (unsigned char)ram_offset;
    out[34] = device_local;
}

static void locate(void)
{
    static const unsigned char before[] = {
        0x8b,0x48,0x38,0x8b,0xd1,0x83,0xc9,0x01,0x89,0x48,0x38,
        0x8b,0x48,0x38,0x83,0xe2,0xfe,0x89,0x50,0x38,
        0xc1,0xe9,0x04,0x83,0xe1,0x0f,0x51,0xe8
    };
    static const unsigned char old[35] = {
        0x8b,0x0d,4,0,0,0,0x83,0xc4,8,0x3b,0xc1,0x89,0x4d,0xfc,
        0x74,5,0x8b,0xc8,0x89,0x4d,0xfc,0x83,0x7d,0xd4,1,
        0x76,5,0xd1,0xe9,0x89,0x4d,0xfc,0x8b,0x55,0xf8
    };
    static const unsigned char after[] = {0x8d,0x4d,0xfc,0x51,0x52,0xe8};
    static const unsigned char memory_test[] = {0x83,0xc0,0xfc,0x83,0xc4,0x18,0x83,0xf8,0x3c};
    unsigned char expected[35], fixed[35];
    uint32_t p, found = 0;
    for (p = 216; p + 41 < length; ++p) {
        if (!bytes(p - 32, before, sizeof(before)) || !bytes(p + 35, after, sizeof(after))) continue;
        /* The memory-probe result is stored in this structure field. The
         * following switch accepts 4..64 MiB. Validate both, not just a number. */
        if (image[p - 216] != 0x89 || image[p - 215] != 0x83
            || !bytes(p - 210, memory_test, sizeof(memory_test))) continue;
        /* Require the nearby VSA-100 PCI device 0x121a:0x0009 dispatch. */
        if (!bytes(p - 90, (const unsigned char *)"\x3d\x1a\x12\x09\x00\x74\x2a", 7))
            continue;
        ram_offset = get32(p - 214);
        if (ram_offset != 0xd0 && ram_offset != 0xd4) continue;
        device_local = image[p + 34];
        if (device_local != 0xf8 && device_local != 0xe0) continue;
        memcpy(expected, old, sizeof(old));
        expected[34] = device_local;
        replacement(fixed);
        if (!bytes(p, expected, 35) && !bytes(p, fixed, 35)) continue;
        if (!executable(p - 216, 257)) continue;
        patch_at = p;
        already = bytes(p, fixed, 35);
        ++found;
    }
    if (found != 1) fail(found ? "Ambiguous mapping code; no changes made."
                              : "Supported VSA-100 mapping code not found; no changes made.");
    ram_offset = get32(patch_at - 214);
    device_local = image[patch_at + 34];
}

/* Parse every internal LE fixup. Rebuild the stream without the one absolute
 * operand replaced by the patch. A source-list record can contain other users
 * of the same symbol: those must survive, with their original target intact. */
static void fixups(void)
{
    uint32_t total = get32(page_table + pages * 4), used = 0;
    uint32_t *offsets = (uint32_t *)calloc(pages + 1, sizeof(uint32_t));
    unsigned char *out = (unsigned char *)malloc(total ? total : 1);
    uint32_t page, removed = 0, memory_refs = 0;
    if (!offsets || !out) fail("Out of memory.");
    for (page = 0; page < pages; ++page) {
        uint32_t pos = records + get32(page_table + page * 4);
        uint32_t end = records + get32(page_table + (page + 1) * 4);
        offsets[page] = used;
        while (pos < end) {
            uint32_t start = pos, st, flags, count, source_pos, prefix_end;
            uint32_t obj, width, i, keep = 0, kept[255];
            if (end - pos < 3) fail("Truncated fixup record.");
            st = image[pos++];
            flags = image[pos++];
            if ((flags & 0x8b) || (st & 0xd0)
                || ((st & 15) != 2 && (st & 15) != 7 && (st & 15) != 8))
                fail("Unsupported LE relocation encoding.");
            count = (st & 32) ? image[pos++] : 1;
            if (!count) fail("Empty source list.");
            source_pos = pos;
            if (!(st & 32)) pos += 2;
            width = (flags & 64) ? 2 : 1;
            if (pos > end || width > end - pos) fail("Truncated fixup object.");
            obj = image[pos];
            if (width == 2) obj |= (uint32_t)image[pos + 1] << 8;
            pos += width;
            if (!obj || obj > object_count) fail("Invalid relocation object.");
            if ((st & 15) != 2) pos += (flags & 16) ? 4 : 2;
            if (flags & 4) pos += (flags & 32) ? 4 : 2;
            prefix_end = pos;
            if (st & 32) {
                source_pos = pos;
                pos += count * 2;
            }
            if (pos > end) fail("Truncated relocation sources.");
            for (i = 0; i < count; ++i) {
                uint32_t at = source_pos + i * 2;
                int displacement = image[at] | ((unsigned int)image[at + 1] << 8);
                long file;
                if (displacement & 0x8000) displacement -= 65536;
                file = (long)page_file(page) + displacement;
                width = ((st & 15) == 2) ? 2 : 4;
                if (file < 0 || !fits((size_t)file, width)) fail("Fixup outside file.");
                if ((uint32_t)file == patch_at - 214) {
                    if ((st & 15) != 7 || (flags & 4)) fail("Unexpected memory-field relocation.");
                    ++memory_refs;
                }
                if ((uint32_t)file < patch_at + 35 && (uint32_t)file + width > patch_at) {
                    if (already || (uint32_t)file != patch_at + 2 || (st & 15) != 7
                        || (flags & 4)) fail("Unexpected relocation into patch area.");
                    ++removed;
                } else {
                    kept[keep++] = at;
                }
            }
            if (keep == count) {
                memcpy(out + used, image + start, pos - start);
                used += pos - start;
            } else if (keep) {
                if (!(st & 32)) fail("Invalid source-list edit.");
                memcpy(out + used, image + start, prefix_end - start);
                out[used + 2] = (unsigned char)keep;
                used += prefix_end - start;
                for (i = 0; i < keep; ++i) {
                    memcpy(out + used, image + kept[i], 2);
                    used += 2;
                }
            }
        }
    }
    offsets[pages] = used;
    if (removed != (already ? 0u : 1u) || memory_refs != 1)
        fail("Required relocations are missing or duplicated.");
    if (!already) {
        memcpy(image + records, out, used);
        memset(image + records + used, 0, total - used);
        for (page = 0; page <= pages; ++page) put32(page_table + page * 4, offsets[page]);
    }
    free(out);
    free(offsets);
}

static unsigned char *load(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    long n;
    unsigned char *b;
    if (!f) fail("Cannot open input file.");
    if (fseek(f, 0, SEEK_END) || (n = ftell(f)) < 0 || n > 16 * 1024 * 1024)
        fail("Cannot determine input size or file too large.");
    rewind(f);
    b = (unsigned char *)malloc(n ? (size_t)n : 1);
    if (!b) fail("Out of memory.");
    if (fread(b, 1, (size_t)n, f) != (size_t)n || fclose(f)) fail("Cannot read input.");
    *size = (size_t)n;
    return b;
}

static void create(const char *path, const unsigned char *b, size_t size)
{
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_BINARY, S_IREAD | S_IWRITE);
    size_t done = 0;
    if (fd < 0) fail("Cannot create output (already exists, or directory not writable).");
    while (done < size) {
        unsigned int chunk = size - done > 16384 ? 16384 : (unsigned int)(size - done);
        int n = write(fd, b + done, chunk);
        if (n <= 0) {
            close(fd);
            remove(path);
            fail("Output write failed; incomplete file removed.");
        }
        done += (unsigned int)n;
    }
    if (close(fd)) fail("Cannot close output.");
}

int main(int argc, char **argv)
{
    int check = 0, arg = 1;
    const char *input, *output = NULL;
    unsigned char fixed[35], *original;
    char *backup, *temporary;
    size_t verify_size;
    unsigned char *verify;
    if (argc > 1 && !strcmp(argv[1], "--check")) { check = 1; ++arg; }
    if (argc - arg < 1 || argc - arg > (check ? 1 : 2)) {
        puts("VSA100 64 MB mapping fix 1.0\n"
             "Usage: vsa64fix --check driver.vxd\n"
             "       vsa64fix driver.vxd [patched.vxd]\n"
             "Without output, creates driver.vxd.bak before replacing input.\n"
             "Works offline. Reboot after installing the patched driver.");
        return 2;
    }
    input = argv[arg++];
    if (arg < argc) output = argv[arg];
    image = load(input, &length);
    original = (unsigned char *)malloc(length ? length : 1);
    if (!original) fail("Out of memory.");
    memcpy(original, image, length);
    read_le();
    locate();
    fixups();
    printf("%s at file offset 0x%lX; memory field +0x%lX, device local -0x%X.\n",
           already ? "Already patched" : "Recognized mapping code",
           (unsigned long)patch_at, (unsigned long)ram_offset, 256 - device_local);
    if (already || check) {
        puts("No files changed.");
        free(original);
        free(image);
        return 0;
    }
    replacement(fixed);
    memcpy(image + patch_at, fixed, 35);
    /* Run the same validation on the completed image before any disk write. */
    read_le();
    locate();
    if (!already) fail("Internal patch verification failed.");
    fixups();
    if (output) {
        create(output, image, length);
    } else {
        backup = (char *)malloc(strlen(input) + 5);
        temporary = (char *)malloc(strlen(input) + 9);
        if (!backup || !temporary) fail("Out of memory.");
        strcpy(backup, input); strcat(backup, ".bak");
        strcpy(temporary, input); strcat(temporary, ".64tmp");
        /* Exclusively create and verify the replacement and backup before
         * replacing the input. A failed rename leaves the backup recoverable. */
        {
            FILE *existing = fopen(backup, "rb");
            if (existing) {
                fclose(existing);
                fail("Backup already exists; no files changed.");
            }
        }
        create(temporary, image, length);
        verify = load(temporary, &verify_size);
        if (verify_size != length || memcmp(verify, image, length)) fail("Readback mismatch.");
        free(verify);
        create(backup, original, length);
        if (remove(input) || rename(temporary, input))
            fail("Replacement failed. Restore the original from the .bak file.");
        printf("Original saved to %s\n", backup);
        free(backup); free(temporary);
    }
    puts("Patched successfully. Only single-chip 64 MB devices change mapping size.");
    free(original); free(image);
    return 0;
}
