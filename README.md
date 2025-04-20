# Worksheet 1 Part 2 - Filesystems

## Prerequisites

- C++17 compatible compiler (e.g., `g++` or `clang++`)
- Pico SDK (included as a submodule)
- Make (for building the project)

## Installation

1. Make sure you are in the home directory, if not go to you home directory:

```bash
cd ~
```

2. Create a directory called Pico and navigate to the Pico directory:

```bash
mkdir Pico
```

```bash
cd ~/Pico
```

3. Clone the SDK and navigate into it and update the submodule:

```bash
git clone -b master https://github.com/raspberrypi/pico-sdk.git
```

```bash
cd ~/Pico/pico-sdk
```

```bash
git submodule update --init
```

3. Navigate back to your Pico directory and clone the repository to your Pico directory:

```bash
cd ~/Pico
```

```bash
git clone https://gitlab.uwe.ac.uk/o2-halasa/cap_fs.git
```

## Project Structure

Here is how the file is organized:

```
├── Pico/
│   │
│   ├── cap_fs/
│   │   │
│   │   ├── build/                  Folder contains the compiled output, including my_blink.uf2, which is flashed to the Pico
│   │   │
│   │   ├── cli.c                   Code that handles user commands (like `open`, `write`) entered in the terminal, making the command-line interface work
│   │   ├── cli.h                   Header file for `cli.c`, defining the structure of the command-handling function
│   │   ├── CMakeLists.txt          File used to configure the build process with CMAKE and MAKE
│   │   ├── custom_fgets.c          Code that improves how user input is read, handling things like backspace and ignoring invalid characters
│   │   ├── custom_fgets.h          Header file for `custom_fgets.c`, defining the custom input-reading function
│   │   ├── filesystem.c            Code that manages the filesystem, handling operations like opening, reading, writing, and deleting files
│   │   ├── filesystem.h            Header file for `filesystem.c`, defining the filesystem structures and functions
│   │   ├── flash_ops.c             Code that safely reads and writes data to the Pico’s flash memory, preventing errors
│   │   ├── flash_ops.h             Header file for `flash_ops.c`, defining the flash memory read/write functions
│   │   ├── main.c                  The main program file that starts the application, sets up USB communication, and runs the command loop
│   │   ├── pico_sdk_import.cmake   File that helps include the Pico SDK in the project, needed for building Pico programs
│   │   └── README.md               Project documentation and reflections
│   │
│   └── pico-sdk/                   Pico SDK submodule
```

## Overview of Pico

This worksheet will cover the basics of data storage using the Raspberry Pi Pico's flash memory. The main advantage of the Pico's flash memory is its ability to provide persistent data storage. Unlike random access memory (RAM), which is usually used to store data in programs running on a computer, RAM is volatile which means this data would disapear when the computer is powered off or rebooted.

Although some ARM proccessors have registers which enables them to some persistent data storage, making them able to keep data after reboots. But they still fall short when the system is shut down, where the data would dispear. Persistent data storage is crucial for applications that need to retain information across power cycles, such as saving user preferences, logging sensor data, or storing configuration settings. By leveraging the Pico's flash memory, it can ensure that the data remains safe and accessible even after a reboot or power loss.

The way this flash memory works is

```bash
+-----------------------------+
|        Bootloader           |  <- Reserved for the bootloader (activated on power-up with BOOTSEL)
|-----------------------------|
|        Application Storage  |  <- program code is stored here
|-----------------------------|
|        Unused Memory        |  <- Available for persistent data storage
|-----------------------------|
|        Reserved Space       |  <- Reserved for future use or system purposes
+-----------------------------+
```

1. Bootloader: the first segment of the flash memory is the bootloader which is activated as soon as the pico is connected / powered on and the BOOTSEL button is pressed.
2. Application Storage: the aplication that is to be run on the Pico is stored in the flash memory right after the bootloader.
3. Unused Memory: The Pico has 2MB of flash memory storage, since applications are usually small they dont take as much space; so most of the 2MB are left unused. This unused memory can be repurposed for persistent data storage. However, this must be done with caution as it could be very easy to overwrite the flash memory segment where the application resides.
4. Reserved Space: Some portions of the flash memory may be reserved for system use or future updates. It’s important to avoid overwriting these areas to maintain system stability.

## Supporting Files

The supporting files are files created to intialise the program and have it working as intended.

#### cli files

To start of, there is a header file `cli.h` defines a function called `void execute_command(char *command);`, this function is used to execute the commands the user writes in the command line interface by taking in one argument which is a charecter pointer `char *command` the string the user writes in the interface is expected to include both the command name and arguments, separated by spaces.

The implementation file `cli.c` implements this function. by tokenising the command using `strtok`, breaking it into words based on spaces. a validation check is then done to check if the token is empty or if the user did not enter enough arguments for a command. Following that a series of if-else conditions is used to check which command was entered in order to execute the corresponding operation. Where `strcmp` is used to compare if the token (the first word of the input) is equal to one of the commands, which are:
* `help` / `h` → Displays available commands and their usage.
* `list` → Lists all files stored in the filesystem.
* `delete <filename>` → Deletes a specified file.
* `open  <filename> <mode>` → Opens a file in read (r), write (w), or append (a) mode.
* `close` → Closes the currently opened file.
* `write <data>` → Writes data to the opened file.
* `read <size>` → Reads a specified number of bytes from the opened file.
* `seek <offset> <whence>` → Moves the file position (whence can be 0 for start, 1 for current, 2 for end).

#### CMakeLists file

Moving on `CMakeLists.txt` file is used to configure the build process for this project using CMake, which is a cross-platform build system, it is one of the prerequesets to this project. This file defines how the project is compiled and linked.

First line specifies the minimum version required to build the project, therefore if the version installed on a device is newer it could also work. The second line includes Pico SDK, which has to be cloned to run the program as it provides essential libraries and tools for developing on Raspberry Pi Pico. Moving on, the project name is defined `cap_template` with the languages it uses `C`, `CXX` which is C++, `ASM` which is assembly (it is used by SDK). Then the versions are set for the languages for `C` it is C11 and for `CXX` it is C++17. Then the Pico SDK is Initialised. Then the function `add_excutable` defines the excutable file `cap_template` and then specifies the source files that should be compiled. The next two lines configure the standard I/O for the Raspberry Pi Pico where the first one enables USB-based serial output, and the second one disables UART-based serial output. Moving on, the next line generates additional output formats like the `.uf2` file which is put in the pico when running the program. Finaly, the last line links the Pico Standard Library `pico_stdlib` to the project, providing essential functions such as I/O handling.

```c++
cmake_minimum_required(VERSION 3.13)

include(pico_sdk_import.cmake)

project(my_blink C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(my_blink
  main.c
  flash_ops.c
  filesystem.c
  custom_fgets.c
  cli.c
)

pico_enable_stdio_usb(my_blink 1)
pico_enable_stdio_uart(my_blink 0)

pico_add_extra_outputs(my_blink)

target_link_libraries(my_blink pico_stdlib)
```

#### custom_fgets files

To start of, there is a header file `custom_fgets.h` defines a function called `char* custom_fgets(char* str, int n, FILE* stream);`, this function is a custom implementation of the standard `fgets()` function it enhances standard input handling by providing additional features like handling backspace corrections and ignoring non-printable characters.

The implementation file `custom_fgets.c` implements this function. By initialising an empty string and begining to read characters one by one using `getchar()` making sure it does not exceed `n-1` charecters to keep space for the null terminator. Moving on, if the user presses Enter `\n` or Carriage Return `\r`, the function ends the input and returns the string. While if backspace `/b` or delete `0x7F` was pressed, the function moves the cursor back and prints `\b \b` to visually remove the character. Moving on, it only accepts printable charecters ASCII 32–126 to ensure a clean input. Finaly, it ensures the input string is null-terminated `'\0'` so it is correctly formatted as a C string.

```c++
char* custom_fgets(char* str, int n, FILE* stream) {
    int i = 0;
    while (i < n - 1) {
        int ch = getchar();

        if (ch == '\n' || ch == '\r') {
            str[i] = '\0';
            return str;
        } else if (ch == '\b' || ch == 0x7F) {
            if (i > 0) {
                i--;
                printf("\b \b");
            }
        } else if (ch >= 32 && ch <= 126) {
            str[i++] = (char)ch;
            printf("%c", ch);
        }
        // Non-printable characters are ignored
    }
    str[i] = '\0';
    return str;
}
```

#### main file

The `main.c` file serves as the entry point of the program. first it intialise's standard I/O for USB communication. Then an indefinite loop runs until a USB connection is detected. A pause of 100ms happens each loop to reduce stress on the CPU. Moving on, another indifinite loop runs waiting for user input and "Enter Command: " prompt is displayed on the terminal. Input is read trough the `custom_fgets()` command, and the command is passed to `execute_command()` to be processed and executed.

```c++
int main() {
    stdio_init_all();
    char command[256];

    // Wait for USB connection
    while (!stdio_usb_connected()) {
        sleep_ms(100);
    }

    // Command loop
    while (1) {
        printf("\nEnter command: ");
        custom_fgets(command, sizeof(command), stdin);
        execute_command(command);
    }

    return 0;
}
```

## Part 2

There are 2 important files where the application will be created, a header file `filesystem.h` and an implementation file `filesystem.c`. The `build` folder is where the application is made, the excutable file `my_blink.uf2` is the file that gets passed to the Pico flash memory; in order for the application to run in the Pico. All comments from code have been removed from code snippets in this readme to improve readability and explanation, check the actual files for full comment documentation of the code.

Starting off with the header file `filesystem.h`:

```c++
#define MAX_FILES 10  // Maximum number of files in the filesystem
#define BLOCK_SIZE 256 // Size of each block in flash memory
#define FILESYSTEM_SIZE (MAX_FILES * BLOCK_SIZE) // Total size of filesystem

// File entry structure
typedef struct {
    char filename[256];     // Path of the file
    uint32_t size;      // Size of the file
    bool in_use;        // Indicates if this file entry is in use
} FileEntry;

// File handle structure
typedef struct {
    FileEntry *entry;   // Pointer to the file entry in the file system
    uint32_t position;  // Current position in the file
    char mode;          // 'r' for read, 'w' for write, 'a' for append
} FS_FILE;

FS_FILE* fs_open(const char* path, const char* mode);
void fs_close(FS_FILE* file);
int fs_read(FS_FILE* file, void* buffer, int size);
int fs_write(FS_FILE* file, const void* buffer, int size);
int fs_seek(FS_FILE* file, long offset, int whence);
void fs_list();
int fs_delete(const char* path);
```

The filesystem stores up to 10 files. Each file occupies a block of size 256 bytes. The total filesystem size is 10 (maximum files) * 256 (block size) = 2560 bytes. Moving on to the file entry structure, it stores the name of the file the user specifies in `filename`, and it represents how many bytes are used by the file in `size`, a boolean flag `in_use` is set to check if a file is in use where true returns the file and false means no file is in use.

Moving on to the file header structure where it has a pointer `entry` which points to the corresponding `FileEntry` structure in the filesystem, and the current position in the file for reading/writing is tracked by `position`, also `mode` indicates whether the file is opened by the user in read, write, or append mode.

### Function Declarations

Open function takes in two parameters: the name `path`, and the `mode`. If the mode is `w` write, it checks if the file exists, if it does it overwrites the file, if not it creates the file. If the mode is `a` append, it opens the file and sets the `position` to its `size` so that new data gets added at the end of the file. Finally if the if the mode is `r` read, it checks if the file exists, if it does it it opens the file and sets the `position` to zero so that the user can read from the start of the file.

Close function takes in one parameter, and that is the file name `file` where it checks if the file is open and then closes it by freeing its allocated memory. After that the file is no longer usable unless opened again.

Read function takes in three parameters: the name `file` which is given through the code and not the user if the file is open. And it reads the `size` bytes of data from the file, it also stores the actual data into the `buffer`, then it updates `file->position` to reflect the new location after reading. It also prevents reading beyond `file->size`, it returns the number of bytes read or -1 on failure.

Write function takes in three parameters: the name `file` which is given through the code and not the user if the file is open. And it stores the data to be written in the file in the `buffer`. it also writes the `size` bytes of data from the `buffer`. If file opening mode is `a` then the `file->position` is moved to the end of the file before writing. File size is updated accordingly `file->size`. Finaly, the number of bytes written are returned or -1 on failure.

Seek function takes in three parameters: the name `file` which is given through the code and not the user if the file is open. And it takes the bytes to seek `offset`, also the `whence` which decides in which direction the file’s current position `file->position` should move, where if it is zero `SEEK_SET (0)` it moves to an absolute position (offset from start), while if it is one `SEEK_SET (1)` it moves forward/backward relative to the current position; finaly, if it is two `SEEK_SET (2)` it moves before/after the end of the file. It returns 0 on success, -1 if the operation is out of bounds.

List function prints all files stored in the filesystem. it displays each file’s name and size.

Delete function takes in on parameter the file name `path` and it deletes a file by setting its `in_use` flag to false. It clears filename and size is set to zero so that the space it used to take up in memory can be used again. The function returns 0 on success of file deletion and -1 if the file does not exist.

Moving on to the implementation file `filesystem.c`, the filesystem is intialised through the following function:

```c++
static FileEntry filesystem[MAX_FILES];

// Initializes the filesystem by marking all files as unused
void fs_init() {
    for (int i = 0; i < MAX_FILES; i++) {
        filesystem[i].in_use = false;
        filesystem[i].size = 0;
        memset(filesystem[i].filename, 0, sizeof(filesystem[i].filename));
    }
}
```

An instance of the `FileEntry` structure is intialised in the name of `filesystem`. The `fs_init` function resets all files by looping through all the files and marking each as not in use and `in_use = false` and by clearing any stored filenames and sizes `size = 0`, that is done to ensure the filesystem starts in a clean state.

Moving on to the open file function:

```c++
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
    
    if (mode[0] == 'w' || mode[0] == 'a') {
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
```

It loops through all files to find an existing file with the same name if it did not, it creates a new one and depending on the mode `w` or `a` it sets the position of the file; either, at the start for `w` or at the end for `a`, if the file was found and it was opened in `w` mode then it gets overwritten as well. If opening a file fails then the function returns a pointer to the file or NULL.

Moving on to close file function:

```c++
void fs_close(FS_FILE* file) {
    if (file) {
        free(file);
    }
}
```

This function releases memory allocated for the file handle, and it does not delete the file it just colses access to it.

Moving on to read file function:

```c++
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
```

It first checks if the file is opened in read mode `r`, if not it returns an error. Then it ensures reading does not exceed file size, and it calls `flash_read_safe()` to read from flash memory. Then the position is moved forward after reading to the places it stops reading.

Moving on to the write function:

```c++
int fs_write(FS_FILE* file, const void* buffer, int size) {
    if (!file || (file->mode != 'w' && file->mode != 'a')) {
        printf("Error: File is not open in write or append mode\n");
        return -1;
    }
    if (file->position + size > BLOCK_SIZE) {
        printf("Error: Write exceeds block size\n");
        return -1;
    }

    uint32_t base_offset = (file->entry - filesystem) * BLOCK_SIZE;
    uint8_t temp_buffer[BLOCK_SIZE];
    int original_size = size;

    if (file->mode == 'a' && file->entry->size > 0) {
        flash_read_safe(base_offset, temp_buffer, file->entry->size);
        memcpy(temp_buffer + file->entry->size, buffer, size);
        size = file->entry->size + size;
        buffer = temp_buffer;
        file->position = 0;
    } else {
        memcpy(temp_buffer, buffer, size);
    }

    flash_write_safe(base_offset + file->position, buffer, size);
    file->position += original_size;
    file->entry->size = (file->mode == 'a') ? file->entry->size + original_size : original_size;
    return original_size;
}
```

First it ensures the file is open in `w` or `a` mode, if not it returns an error. Then it makes sure to prevent writing beyond `BLOCK_SIZE` and returns an error. A temporary buffer `temp_buffer` is created to handle the data. If the mode is `a` and the file already has data (`file->entry->size > 0`), it reads the existing data into `temp_buffer` using `flash_read_safe()`, `appends` the new data from buffer to the end, adjusts the total `size`, and resets the `file->position` to 0 for writing the combined data. If the mode is `w` or the file is empty, it simply copies the new data into `temp_buffer`. The `flash_write_safe()` function then writes the data to flash memory at the appropriate offset. Finally, it updates the `file->position` by the original data size and sets the `file->entry->size` in append mode, it adds the new data size to the existing size, while in write mode, it sets the size to the new data size. The function returns the number of bytes written (`original_size`).

Moving on to the seek function:

```c++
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
```

First it checks if a file is open, then depending on the whence set by the users it seeks; so if it was `0` then it seeks normally moving to absolute position from the start of the file, if `1` it moves deppending on where the `file->position` is, and if it was `2` it starts seeking from the end of the file. If the whence was something else then it returns an error. It also makes sure that seeking does not go out of bounds.

Moving on to list files function:

```c++
void fs_list() {
    printf("\nFiles in Filesystem:\n");
    for (int i = 0; i < MAX_FILES; i++) {
        if (filesystem[i].in_use) {
            printf("%s (Size: %d bytes)\n", filesystem[i].filename, filesystem[i].size);
        }
    }
}
```

This function loops through all the files, and through each loop it prints the name and size of the stored file.

Moving on to the delete file function:

```c++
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
```

This function loops through all files to try and find the file name the user stated, then it marks it as unused and it clears its metadata, it returns zero if deleted successfully, or -1 if the file was not found.

### Building and running

1. Make sure you are inside the build directory of `cap_fs`, if not go to the build directory:

```bash
cd ~/Pico/cap_fs/build
```

2. Make sure to give the `pico-sdk` path to the compiler here is mine, make sure to change the username:

```bash
export PICO_SDK_PATH=/Users/omarhalasa/Pico/pico-sdk
```

3. Run `cmake` to intialize and generate the necessary build files:

```bash
cmake ..
```

4. Run `make` to compile the source code into an excutable:

```bash
make
```

5. Navigate to the build directory from your file explorer, and look for `.uf2` file, it should be named `my_blink.uf2`.

6. Press the button on the Pico while plugging it into the computer. This will make it appear as a flash drive to the computer, it could have any name, mine is called `RPI-RP2`.

7. Drag the `.uf2` file and drop it in the connected pico flash drive.

8. Open the terminal cmd app and run the following command to to obtain the name and location of the pico, my output is `/dev/tty.usbmodem1201`:

```bash
ls /dev/tty.usb*
```

9. Run `screen` command at baud rate of 115200, to the output of the previous step to activate the program through your pico:

```bash
screen /dev/tty.usbmodem1201 115200
```

### Expected output of Part 2

Here is the expected output of program, I ran the commands inorder to test them:

![Part 2 file output](part2-1.png)
![Part 2 file output](part2-2.png)
![Part 2 file output](part2-3.png)
![Part 2 file output](part2-4.png)
![Part 2 file output](part2-5.png)
![Part 2 file output](part2-6.png)

### Reflection on the test results

The test results validate the functionality of the simple filesystem implemented for the Raspberry Pi Pico's flash memory, successfully meeting the project objectives. The system supports all required operations: `open`, `close`, `read`, `write`, `seek`, `list`, and `delete`.

**Functionality**: The `delete test.txt` command works as expected, removing the file, with the subsequent `list` command reflecting the updated filesystem (showing `test.txt` to `test10.txt`). The `open` command handles different modes (`r`, `w`, `a`) correctly e.g., open test.txt w succeeds, while open test11.txt w fails for reaching file limit, demonstrating proper error handling. Writing `Hello Omar` (10 bytes) and appending `this is pico` to `test.txt` results in a 23-byte file, which is accurately read back as `Hello Omar this is pico`. The `seek 10 0` followed by `read 13` correctly returns `this is pico`, confirming precise file positioning. Mode-specific errors, like attempting to `read` in write mode, are handled appropriately.

**Challenges an limitations**: The main challenge was trying to implement the advanced file system using FAT table, as it was near impossible to make it work correctly and therefore I decided to stick with the simple file system.