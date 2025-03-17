#include "cli.h"
#include "filesystem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "custom_fgets.h"

FS_FILE* active_file = NULL;

// Function: execute_command
// Parses and executes commands related to flash memory operations.
//
// Parameters:
// - command: A string containing the command and its arguments.
//
// The function supports the following commands:
// - FLASH_WRITE: Writes data to flash memory.
// - FLASH_READ: Reads data from flash memory.
// - FLASH_ERASE: Erases a sector of flash memory.
//
// Each command expects specific arguments following the command name.
void execute_command(char *command) {
    // Split the command string into tokens
    char *token = strtok(command, " ");

    // Check for an empty or invalid command
    if (token == NULL) {
        printf("\nInvalid command\n"
        "\nvalid commands are:\n"
        "\nlist: lists all files in the flash memory\n"
        "\ndelete [filename]: deletes file specified in the flash memory\n"
        "\nopen [filename] [mode(w,r,a)]: opens/creates a file\n"
        "\nclose: closes the opened file\n"
        "\nwrite [data to be written]: write data in file, only works if file is open in w and a modes, deppending on the mode it overwrites or adds writing to the end of the file\n"
        "\nread [bytes]: reads specified bytes of the code, only works if file is open in r mode\n"
        "\nseek [bytes] [whence(0,1,2)]: seeks inside the file to specific bytes, if whence is 0 it starts seek from start of file, if 1 starts from current position, if 2 starts from the last written data\n"
        );
        return;
    }
    // Handle help to show available commands
    else if (strcmp(token, "help") == 0 || strcmp(token, "h") == 0) {
        printf("\nlist: lists all files in the flash memory\n"
        "\ndelete [filename]: deletes file specified in the flash memory\n"
        "\nopen [filename] [mode(w,r,a)]: opens/creates a file\n"
        "\nclose: closes the opened file\n"
        "\nwrite [data to be written]: write data in file, only works if file is open in w and a modes, deppending on the mode it overwrites or adds writing to the end of the file\n"
        "\nread [bytes]: reads specified bytes of the code, only works if file is open in r mode\n"
        "\nseek [bytes] [whence(0,1,2)]: seeks inside the file to specific bytes, if whence is 0 it starts seek from start of file, if 1 starts from current position, if 2 starts from the last written data\n"
        );
    }

    // Handle the open command
    else if (strcmp(token, "open") == 0) {
        // Parse the address
        token = strtok(NULL, " ");
        if (token == NULL) {
            printf("\nopen requires a filename and mode\n");
            return;
        }
        char filename[256];
        strncpy(filename, token, sizeof(filename));

        token = strtok(NULL, " ");
        if (token == NULL) {
            printf("\nopen requires a mode\n");
            return;
        }
        char mode[10];
        strncpy(mode, token, sizeof(mode));
        
        active_file = fs_open(filename, mode);
        if (!active_file) {
            printf("\nFailed to open file\n");
        } else {
            printf("\nFile opened successfully\n");
        }
    }
    // Handle the close command
    else if (strcmp(token, "close") == 0) {
        if (!active_file) {
            printf("\nNo file is currently open\n");
            return;
        }
        fs_close(active_file);
        active_file = NULL;
        printf("\nFile closed successfully\n");
    }
    // Handle the write command
    else if (strcmp(token, "write") == 0) {
        if (!active_file) {
            printf("\nNo file is currently open\n");
            return;
        }
        token = strtok(NULL, "\"");
        if (token == NULL) {
            printf("\nInvalid data format for write\n");
            return;
        }
        fs_write(active_file, token, strlen(token));
        printf("\nData written successfully\n");
    }
    // Handle the read command
    else if (strcmp(token, "read") == 0) {
        if (!active_file) {
            printf("\nNo file is currently open\n");
            return;
        }
        token = strtok(NULL, " ");
        if (token == NULL) {
            printf("\nInvalid length for read\n");
            return;
        }
        size_t length = atoi(token);

        uint8_t buffer[length];
        fs_read(active_file, buffer, length);
        printf("\nData: %s\n", buffer);
    }
    // Handle the seek command
    else if (strcmp(token, "seek") == 0) {
        if (!active_file) {
            printf("\nNo file is currently open\n");
            return;
        }
        token = strtok(NULL, " ");
        if (token == NULL) {
            printf("\nInvalid offset\n");
            return;
        }
        long offset = atol(token);
        
        token = strtok(NULL, " ");
        if (token == NULL) {
            printf("\nInvalid whence\n");
            return;
        }
        int whence = atoi(token);
        
        if (fs_seek(active_file, offset, whence) == 0) {
            printf("\nSeek successful\n");
        } else {
            printf("\nSeek failed\n");
        }
    }
    // Handle the list command
    else if (strcmp(token, "list") == 0) {
        fs_list();
    }
    // Handle the delete command
    else if (strcmp(token, "delete") == 0) {
        // Parse the address
        token = strtok(NULL, " ");
        if (token == NULL) {
            printf("\ndelete requires a filename\n");
            return;
        }
        if (fs_delete(token) == 0) {
            printf("\nFile deleted successfully\n");
        } else {
            printf("\nFile deletion failed\n");
        }
    }
    else {
        printf("\nUnknown command\n");
    }
}