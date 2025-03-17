#include "filesystem.h"
#include "flash_ops.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

static FileEntry filesystem[MAX_FILES];

// Initializes the filesystem by marking all files as unused
void fs_init() {
    for (int i = 0; i < MAX_FILES; i++) {
        filesystem[i].in_use = false;
        filesystem[i].size = 0;
        memset(filesystem[i].filename, 0, sizeof(filesystem[i].filename));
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
    for (int i = 0; i < MAX_FILES; i++) {
        if (filesystem[i].in_use && strcmp(filesystem[i].filename, path) == 0) {
            FS_FILE* file = malloc(sizeof(FS_FILE));
            file->entry = &filesystem[i];
            file->position = (mode[0] == 'a') ? file->entry->size : 0;
            file->mode = mode[0];
            return file;
        }
    }
    
    if (mode[0] == 'w' || mode[0] == 'a') { // Create a new file if mode is write or append
        for (int i = 0; i < MAX_FILES; i++) {
            if (!filesystem[i].in_use) {
                filesystem[i].in_use = true;
                strncpy(filesystem[i].filename, path, sizeof(filesystem[i].filename));
                filesystem[i].size = 0;
                
                FS_FILE* file = malloc(sizeof(FS_FILE));
                file->entry = &filesystem[i];
                file->position = (mode[0] == 'a') ? file->entry->size : 0;
                file->mode = mode[0];
                return file;
            }
        }
    }
    return NULL;
}

/**
 * Closes the specified file.
 *
 * @param file A pointer to the file to be closed.
 */
void fs_close(FS_FILE* file) {
    if (file) {
        free(file);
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
        return -1;
    }
    if (file->position + size > file->entry->size) {
        size = file->entry->size - file->position; // Adjust size to not read beyond file content
    }
    flash_read_safe((file->entry - filesystem) * BLOCK_SIZE + file->position, buffer, size);
    file->position += size;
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
        return -1;
    }
    flash_write_safe((file->entry - filesystem) * BLOCK_SIZE + file->position, buffer, size);
    file->position += size;
    file->entry->size += size;
    return size;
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
    if (whence == SEEK_SET) new_position = offset;
    else if (whence == SEEK_CUR) new_position = file->position + offset;
    else if (whence == SEEK_END) new_position = file->entry->size + offset;
    else return -1; // Invalid whence

    if (new_position < 0 || new_position > file->entry->size) {
        return -1; // Out of bounds
    }
    file->position = new_position;
    return 0;
}

void fs_list() {
    printf("\nFiles in Filesystem:\n");
    for (int i = 0; i < MAX_FILES; i++) {
        if (filesystem[i].in_use) {
            printf("%s (Size: %d bytes)\n", filesystem[i].filename, filesystem[i].size);
        }
    }
}

int fs_delete(const char* path) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (filesystem[i].in_use && strcmp(filesystem[i].filename, path) == 0) {
            filesystem[i].in_use = false;
            filesystem[i].size = 0;
            memset(filesystem[i].filename, 0, sizeof(filesystem[i].filename));
            return 0; // Success
        }
    }
    return -1; // File not found
}