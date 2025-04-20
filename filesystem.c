#include "filesystem.h"
#include "flash_ops.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

static FileEntry filesystem[MAX_FILES]; // Array to store filesystem entries

/**
 * Initializes the filesystem by marking all files as unused
 */
void fs_init() {
    for (int i = 0; i < MAX_FILES; i++) {
        filesystem[i].in_use = false; // Mark entry as available
        filesystem[i].size = 0; // Set file size to zero
        memset(filesystem[i].filename, 0, sizeof(filesystem[i].filename)); // Clear filename
    }
}

/**
 * Opens a file with the specified path and mode.
 *
 * @param path The path of the file to be opened.
 * @param mode The mode in which the file should be opened.
 * @return A pointer to the opened file, or NULL if an error occurred.
 */
FS_FILE* fs_open(const char* path, const char* mode) {
    // Check for existing file
    for (int i = 0; i < MAX_FILES; i++) {
        if (filesystem[i].in_use && strcmp(filesystem[i].filename, path) == 0) {
            FS_FILE* file = malloc(sizeof(FS_FILE)); // Allocate memory for file handle
            file->entry = &filesystem[i]; // Point to filesystem entry
            file->position = (mode[0] == 'a') ? file->entry->size : 0; // Set position based on mode
            file->mode = mode[0]; // Store file mode
            return file;
        }
    }
    
    // Create new file if in write or append mode
    if (mode[0] == 'w' || mode[0] == 'a') { // Create a new file if mode is write or append
        for (int i = 0; i < MAX_FILES; i++) {
            if (!filesystem[i].in_use) {
                filesystem[i].in_use = true; // Mark entry as used
                strncpy(filesystem[i].filename, path, sizeof(filesystem[i].filename)); // Copy filename
                filesystem[i].size = 0; // Initialize size to zero
                
                FS_FILE* file = malloc(sizeof(FS_FILE)); // Allocate file handle
                file->entry = &filesystem[i];
                file->position = (mode[0] == 'a') ? file->entry->size : 0;
                file->mode = mode[0];
                return file;
            }
        }
    }
    return NULL; // No space available or file not found
}

/**
 * Closes the specified file.
 *
 * @param file A pointer to the file to be closed.
 */
void fs_close(FS_FILE* file) {
    if (file) {
        free(file); // Free the allocated file handle memory
    }
}

/**
 * Reads data from the specified file into the provided buffer.
 *
 * @param file   A pointer to the file from which to read.
 * @param buffer A pointer to the buffer where the read data will be stored.
 * @param size   The maximum number of bytes to read.
 * @return The number of bytes read, or -1 if an error occurred.
 */
int fs_read(FS_FILE* file, void* buffer, int size) {
    if (!file || file->mode != 'r') {
        printf("Error: File is not open in read mode\n");
        return -1;
    }
    if (file->position >= file->entry->size) {
        return -1; // End of file reached
    }
    // Debugging
    // printf("Debug: Reading from position %d\n", file->position);
    if (file->position + size > file->entry->size) {
        size = file->entry->size - file->position; // Adjust size to not read beyond file content
    }
    flash_read_safe((file->entry - filesystem) * BLOCK_SIZE + file->position, buffer, size); // Read from flash
    // Debugging
    // printf("Debug: Read %d bytes: ", size);
    // for (int i = 0; i < size; i++) {
    //     printf("%02x ", ((unsigned char*)buffer)[i]);
    // }
    // printf("\n");
    file->position += size; // Update file position
    return size;
}

/**
 * Writes data from the provided buffer to the specified file.
 *
 * @param file   A pointer to the file to which to write.
 * @param buffer A pointer to the buffer containing the data to be written.
 * @param size   The number of bytes to write.
 * @return The number of bytes written, or -1 if an error occurred.
 */
int fs_write(FS_FILE* file, const void* buffer, int size) {
    if (!file || (file->mode != 'w' && file->mode != 'a')) {
        printf("Error: File is not open in write or append mode\n");
        return -1;
    }
    if (file->position + size > BLOCK_SIZE) {
        printf("Error: Write exceeds block size\n");
        return -1; // Would exceed block size limit
    }

    uint32_t base_offset = (file->entry - filesystem) * BLOCK_SIZE;
    uint8_t temp_buffer[BLOCK_SIZE];
    int original_size = size; // Store original input size

    // If append mode and file has existing data, read it first
    if (file->mode == 'a' && file->entry->size > 0) {
        flash_read_safe(base_offset, temp_buffer, file->entry->size);
        memcpy(temp_buffer + file->entry->size, buffer, size);
        size = file->entry->size + size; // Total size to write
        buffer = temp_buffer; // Write the combined buffer
        file->position = 0; // Start writing from the beginning
    } else {
        // For write mode, just use the provided buffer
        memcpy(temp_buffer, buffer, size);
    }

    // printf("Debug: Writing %d bytes at position %d: %s\n", size, file->position, (char*)buffer);
    flash_write_safe(base_offset + file->position, buffer, size); // Write to flash
    file->position += original_size; // Update file position
    file->entry->size = (file->mode == 'a') ? file->entry->size + original_size : original_size; // Update file size
    return original_size;
}

/**
 * Sets the file position indicator for the specified file.
 *
 * @param file   A pointer to the file to seek in.
 * @param offset The number of bytes to offset from the specified position.
 * @param whence The position from which to calculate the offset.
 * @return 0 if successful, or -1 if an error occurred.
 */
int fs_seek(FS_FILE* file, long offset, int whence) {
    if (!file) return -1;
    int new_position;
    if (whence == SEEK_SET) new_position = offset; // Set absolute position
    else if (whence == SEEK_CUR) new_position = file->position + offset; // Offset from current
    else if (whence == SEEK_END) new_position = file->entry->size + offset; // Offset from end
    else return -1; // Invalid whence

    if (new_position < 0 || new_position > file->entry->size) {
        return -1; // Out of bounds
    }
    file->position = new_position;
    // Debugging
    // printf("Debug: Seek to position %d\n", file->position);
    return 0;
}

/**
 * Lists all files currently stored in the filesystem
 */
void fs_list() {
    printf("\nFiles in Filesystem:\n");
    for (int i = 0; i < MAX_FILES; i++) {
        if (filesystem[i].in_use) {
            printf("%s (Size: %d bytes)\n", filesystem[i].filename, filesystem[i].size); // Print file info
        }
    }
}

/**
 * Deletes a file with the specified path from the filesystem
 *
 * @param path The path of the file to delete
 * @return 0 if successful, -1 if file not found
 */
int fs_delete(const char* path) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (filesystem[i].in_use && strcmp(filesystem[i].filename, path) == 0) {
            filesystem[i].in_use = false; // Mark as unused
            filesystem[i].size = 0; // Reset size
            memset(filesystem[i].filename, 0, sizeof(filesystem[i].filename)); // Clear filename
            return 0; // Success
        }
    }
    return -1; // File not found
}