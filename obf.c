#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <limits.h>
#include <errno.h>

#define VERSION "1.1.0"
#define MAGIC_NUMBER 0x5A4F4246
#define MAX_FILE_SIZE (1ULL << 30)  // 1GB limit
#define MIN_KEY 1
#define MAX_KEY UINT_MAX

typedef struct {
    unsigned int magic;
    unsigned int version;
    unsigned long long size;  // Changed to support larger files
    unsigned char salt[16];
} Header;

void print_usage(const char* program_name) {
    printf("obf v%s \n", VERSION);
    printf("Usage: %s [OPTIONS] input output\n", program_name);
    printf("Options:\n");
    printf("  -e, --encrypt\n");
    printf("  -d, --decrypt\n");
    printf("  -k, --key KEY\n");
    printf("  -h, --help\n");
}

// Validate file size
int validate_file_size(unsigned long long size) {
    if (size == 0) {
        fprintf(stderr, "Error: File is empty\n");
        return 0;
    }
    if (size > MAX_FILE_SIZE) {
        fprintf(stderr, "Error: File too large (max %llu bytes)\n", MAX_FILE_SIZE);
        return 0;
    }
    return 1;
}

// Validate key
int validate_key(unsigned int key) {
    if (key < MIN_KEY || key > MAX_KEY) {
        fprintf(stderr, "Error: Invalid key value (must be between %u and %u)\n", MIN_KEY, MAX_KEY);
        return 0;
    }
    return 1;
}

// Safe integer parsing
int safe_atoi(const char* str, unsigned int* result) {
    char* endptr;
    long long val = strtoll(str, &endptr, 10);
    
    if (*endptr != '\0') {
        fprintf(stderr, "Error: Invalid number format: %s\n", str);
        return 0;
    }
    
    if (val < 0 || val > UINT_MAX) {
        fprintf(stderr, "Error: Number out of range: %s\n", str);
        return 0;
    }
    
    *result = (unsigned int)val;
    return 1;
}

// Verify magic number and version
int verify_header(const Header* header) {
    if (header->magic != MAGIC_NUMBER) {
        fprintf(stderr, "Error: Invalid file format (wrong magic number)\n");
        return 0;
    }
    
    if (!validate_file_size(header->size)) {
        return 0;
    }
    
    return 1;
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        print_usage(argv[0]);
        return 1;
    }

    // Initialize random number generator
    srand((unsigned int)time(NULL));

    int mode = 0;
    unsigned int key = (unsigned int)time(NULL);
    char* input_file = NULL;
    char* output_file = NULL;

    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-e") == 0 || strcmp(argv[i], "--encrypt") == 0) {
            mode = 1;
        } else if (strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--decrypt") == 0) {
            mode = 2;
        } else if (strcmp(argv[i], "-k") == 0 || strcmp(argv[i], "--key") == 0) {
            if (i + 1 < argc) {
                if (!safe_atoi(argv[++i], &key)) {
                    return 1;
                }
            } else {
                fprintf(stderr, "Error: -k/--key requires an integer value\n");
                return 1;
            }
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (input_file == NULL) {
            input_file = argv[i];
        } else if (output_file == NULL) {
            output_file = argv[i];
        }
    }

    // Validate mode
    if (mode == 0) {
        fprintf(stderr, "Error: Missing mode (-e or -d)\n");
        return 1;
    }

    // Validate file parameters
    if (input_file == NULL || output_file == NULL) {
        fprintf(stderr, "Error: Missing input or output file\n");
        return 1;
    }

    if (!validate_key(key)) {
        fprintf(stderr, "Error: Invalid key value (must be between %u and %u)\n", MIN_KEY, MAX_KEY);
        return 1;
    }

    // Open input file
    FILE* in_file = fopen(input_file, "rb");
    if (in_file == NULL) {
        fprintf(stderr, "Error: Cannot open input file '%s': %s\n", input_file, strerror(errno));
        return 1;
    }

    // Open output file
    FILE* out_file = fopen(output_file, "wb");
    if (out_file == NULL) {
        fprintf(stderr, "Error: Cannot open output file '%s': %s\n", output_file, strerror(errno));
        fclose(in_file);
        return 1;
    }

    if (mode == 1) {  // Encryption mode
        // Get file size
        if (fseek(in_file, 0, SEEK_END) != 0) {
            fprintf(stderr, "Error: Cannot seek to end of file: %s\n", strerror(errno));
            fclose(in_file);
            fclose(out_file);
            return 1;
        }
        
        long long file_size = ftell(in_file);
        if (file_size < 0) {
            fprintf(stderr, "Error: Cannot determine file size: %s\n", strerror(errno));
            fclose(in_file);
            fclose(out_file);
            return 1;
        }
        
        unsigned long long size = (unsigned long long)file_size;
        if (!validate_file_size(size)) {
            fclose(in_file);
            fclose(out_file);
            return 1;
        }

        // Generate salt
        unsigned char salt[16];
        for (int i = 0; i < 16; i++) {
            salt[i] = (unsigned char)(rand() % 256);
        }

        // Create header
        Header header = {
            .magic = MAGIC_NUMBER,
            .version = 1,
            .size = size,
        };
        memcpy(header.salt, salt, 16);

        // Write header
        if (fwrite(&header, sizeof(Header), 1, out_file) != 1) {
            fprintf(stderr, "Error: Cannot write header: %s\n", strerror(errno));
            fclose(in_file);
            fclose(out_file);
            return 1;
        }

        // Allocate buffer
        unsigned char* buffer = (unsigned char*)malloc(size);
        if (buffer == NULL) {
            fprintf(stderr, "Error: Memory allocation failed\n");
            fclose(in_file);
            fclose(out_file);
            return 1;
        }

        // Read input file
        if (fseek(in_file, 0, SEEK_SET) != 0) {
            fprintf(stderr, "Error: Cannot seek to beginning of file: %s\n", strerror(errno));
            free(buffer);
            fclose(in_file);
            fclose(out_file);
            return 1;
        }
        
        size_t bytes_read = fread(buffer, 1, size, in_file);
        if (bytes_read != size) {
            fprintf(stderr, "Error: Incomplete read (%zu of %llu bytes): %s\n", 
                    bytes_read, size, strerror(errno));
            free(buffer);
            fclose(in_file);
            fclose(out_file);
            return 1;
        }

        // Encrypt data
        for (unsigned long long i = 0; i < size; i++) {
            // XOR with key
            buffer[i] ^= (unsigned char)((key >> (i % 24)) & 0xFF);
            // XOR with salt
            buffer[i] ^= salt[i % 16];
        }

        
        // Update header with checksum
        fseek(out_file, 0, SEEK_SET);
        fwrite(&header, sizeof(Header), 1, out_file);

        // Write encrypted data
        if (fwrite(buffer, 1, size, out_file) != size) {
            fprintf(stderr, "Error: Cannot write encrypted data: %s\n", strerror(errno));
            free(buffer);
            fclose(in_file);
            fclose(out_file);
            return 1;
        }

        free(buffer);
        printf("Success: Encrypted '%s' -> '%s' (key: %u)\n", input_file, output_file, key);

    } else {  // Decryption mode
        // Read header
        Header header;
        if (fread(&header, sizeof(Header), 1, in_file) != 1) {
            fprintf(stderr, "Error: Cannot read header: %s\n", strerror(errno));
            fclose(in_file);
            fclose(out_file);
            return 1;
        }

        // Verify header
        if (!verify_header(&header)) {
            fclose(in_file);
            fclose(out_file);
            return 1;
        }

        // Allocate buffer
        unsigned char* buffer = (unsigned char*)malloc(header.size);
        if (buffer == NULL) {
            fprintf(stderr, "Error: Memory allocation failed\n");
            fclose(in_file);
            fclose(out_file);
            return 1;
        }

        // Read encrypted data
        size_t bytes_read = fread(buffer, 1, header.size, in_file);
        if (bytes_read != header.size) {
            fprintf(stderr, "Error: Incomplete read (%zu of %llu bytes): %s\n", 
                    bytes_read, header.size, strerror(errno));
            free(buffer);
            fclose(in_file);
            fclose(out_file);
            return 1;
        }

        // Decrypt data
        for (unsigned long long i = 0; i < header.size; i++) {
            // XOR with salt
            buffer[i] ^= header.salt[i % 16];
            // XOR with key
            buffer[i] ^= (unsigned char)((key >> (i % 24)) & 0xFF);
        }

        // Write decrypted data
        if (fwrite(buffer, 1, header.size, out_file) != header.size) {
            fprintf(stderr, "Error: Cannot write decrypted data: %s\n", strerror(errno));
            free(buffer);
            fclose(in_file);
            fclose(out_file);
            return 1;
        }

        free(buffer);
        printf("Success: Decrypted '%s' -> '%s' (key: %u)\n", input_file, output_file, key);
    }

    fclose(in_file);
    fclose(out_file);
    return 0;
}
