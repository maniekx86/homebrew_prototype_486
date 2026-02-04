#ifndef _FAT16_H
#define _FAT16_H

#include <stdint.h>
#include <stdbool.h>
#ifndef IDE_TEST
    #include <ide.h>
#endif


#define FAT16_SUCCESS 0
#define FAT16_DISK_ERROR 1
#define FAT16_INVALID_MBR 2
#define FAT16_NO_FAT16_PART 3
#define FAT16_UNSUPPORTED 4 // ex. bytes per sector not 512
#define FAT16_NOT_INITIALIZED 5
#define FAT16_CANT_OPEN_ROOT 6
#define FAT16_UNKNOWN_DIR_ERROR 7
#define FAT16_NO_SUCH_FILE_OR_DIR 8
#define FAT16_NOT_A_DIR 9
#define FAT16_NOT_A_FILE 10
#define FAT16_FILE_TOO_BIG 11

extern uint32_t fat16_part_start_lba;
extern uint32_t fat16_part_size;
extern uint32_t fat16_region;
extern uint32_t fat16_rootdir_start;
extern uint32_t fat16_current_dir;

extern uint16_t fat16_buffer_word[256];
extern uint8_t* fat16_buffer;

typedef struct {
    uint8_t filename[8];      // Filename
    uint8_t extension[3];     // Extension
    uint8_t attributes;       // File attributes
    uint8_t reserved;         // Reserved
    uint8_t creation_time_tenths; // Creation time in tenths of a second
    // values here are aligned
    uint16_t creation_time;   // Creation time
    uint16_t creation_date;   // Creation date
    uint16_t last_access_date;// Last access date
    uint16_t first_cluster_high; // High 2 bytes of the first cluster number
    uint16_t last_mod_time;   // Last modification time
    uint16_t last_mod_date;   // Last modification date
    uint16_t first_cluster_low; // Low 2 bytes of the first cluster number (fat16)
    uint32_t file_size;       // File size in bytes
} __attribute__((packed)) fat16_file_entry;


/// @brief Search for first FAT16 partition in MBR and initialize it
/// @return FAT16_ result code
uint8_t fat16_search_and_init();

uint8_t fat16_open_dir(uint16_t start_cluster); // open dir by cluster and reset pointers for listing

extern uint16_t fat16_current_dir_entry_i;
extern fat16_file_entry fat16_current_dir_entry;

// directory listing
bool fat16_next_dir_entry(); // go to next folder dir entry, false on end, true on error/end

/// @brief Get current directory listing file entry name.
/// @param name Returned name
void fat16_get_dir_entry_name(char* name);
bool fat16_get_dir_entry_isdir();
uint32_t fat16_get_dir_entry_size();
void fat16_dir_entry_reset_i();
/// @brief Get current directory name
/// @param name Returned name
void fat16_get_current_dir_name(char *name);
// directory control
uint8_t fat16_dir_cd(char* name);

// file functions
uint8_t fat16_open_file(char* filename);
uint8_t fat16_fread(uint8_t *buffer, uint32_t size);
uint32_t fat16_fsize();

#endif // _FAT16_H