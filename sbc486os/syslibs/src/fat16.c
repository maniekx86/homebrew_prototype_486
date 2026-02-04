#include <stdint.h>
#include <stdbool.h>
#include <string.h>


#include <printf.h> // DEBUG! REMOVE IN FUTURE


#include "../include/fat16.h"


uint32_t fat16_part_start_lba = 0; // 0 means no open partition
uint32_t fat16_part_size;

uint32_t fat16_region; // fat region
uint32_t fat16_rootdir_start;
uint32_t fat16_data_lba;
uint8_t fat16_sectors_per_cluster;

#define f16startlba fat16_part_start_lba

uint16_t fat16_root_entries;

uint16_t fat16_buffer_word[256];
uint8_t* fat16_buffer = (uint8_t*)fat16_buffer_word;

uint16_t fat16_dir_clusters_buf[256];
uint16_t fat16_dir_clusters; // amount of clusters

char fat16_cur_dir_name[16];

uint32_t fat16_current_dir;

// optimized read
static bool fat16_read_sectors(uint32_t lba, uint16_t *buffer, uint8_t sectors_amount) {
    static uint32_t last_read_sector = -1;
    static uint8_t last_read_sectors_amount = 0;

    if(last_read_sector == lba && last_read_sectors_amount == sectors_amount) return true; // skip

    if(ide_read_sectors(lba, buffer, sectors_amount)) {
        last_read_sector = lba;
        last_read_sectors_amount = sectors_amount;
        return true;
    } else {
        return false;
    }
}


// filename conversion
// Converts a user filename (e.g., "test.bin") into a FAT16 short name "TEST    BIN"
static void fat16_convert_to_fat_filename(const char *input, char *output) {
    // Clear output
    for(int i=0;i<11;i++) {
        output[i] = ' ';
    }

    // Split name / extension
    const char *dot = NULL;
    for(const char *p = input; *p; p++) {
        if(*p == '.') {
            dot = p;
        }
    }

    // Copy name part (up to 8 chars, uppercase)
    int idx = 0;
    for(const char *p = input; *p && p != dot && idx < 8; p++) {
        if(*p != '.') {
            output[idx++] = (*p >= 'a' && *p <= 'z') ? (*p - 32) : *p;
        }
    }

    // Copy extension part (3 chars, uppercase)
    if(dot) {
        idx = 8;
        for(const char *p = dot + 1; *p && idx < 11; p++) {
            output[idx++] = (*p >= 'a' && *p <= 'z') ? (*p - 32) : *p;
        }
    }
}

// Converts  FAT16 short name (e.g., "TEST    BIN") back to something like "TEST.BIN"
static void fat16_convert_from_fat_filename(const char *fatname, char *output) {
    // fatname[0..7] = name, fatname[8..10] = extension
    // Trim trailing spaces in name
    int endName = 7;
    while(endName >= 0 && fatname[endName] == ' ') {
        endName--;
    }
    // Copy name
    int idx = 0;
    for(int i=0; i <= endName; i++) {
        output[idx++] = (fatname[i] == ' ') ? '\0' : fatname[i];
    }
    // Trim extension
    int endExt = 10;
    while(endExt >= 8 && fatname[endExt] == ' ') {
        endExt--;
    }
    // If there is an extension
    if(endExt >= 8) {
        output[idx++] = '.';
        for(int i = 8; i <= endExt; i++) {
            output[idx++] = (fatname[i] == ' ') ? '\0' : fatname[i];
        }
    }
    output[idx] = '\0';
}




uint8_t fat16_search_and_init() {
    uint8_t partition_type;
    uint16_t bytes_per_sector;

    uint16_t reserved_sectors;

    uint16_t sectors_per_fat;
    uint8_t fat_copies;
    

    if(!fat16_read_sectors(0, fat16_buffer_word, 1)) return FAT16_DISK_ERROR;

    //  MBR
    //  0x1FE = 0x55 AND 0x1FF = 0xAA
    //  0x1BE	16	First partition table entry
    //  0x1CE	16	Second partition table entry
    //  0x1DE	16	Third partition table entry
    //  0x1EE	16	Fourth partition table entry
    // important bytes:
    // uint8_t  0x04 - partition type
    // uint32_t 0x08 - LBA partition start
    // uint32_t 0x0C - numbers of sectors in partition

    // check MBR is valid
    if(fat16_buffer[0x1FE] != 0x55 || fat16_buffer[0x1FF] != 0xAA) return FAT16_INVALID_MBR;

    fat16_part_start_lba = 0;

    // search for FAT16 partition
    // FAT16 filesystem ID is 0x04 or 0x06
    for(int i = 0; i < 4; i++) {        
        partition_type = fat16_buffer[0x1BE + i*16 + 0x04]; // 0x04 partition type

        if(partition_type == 0x04 || partition_type == 0x06 || partition_type == 0x0E) {
            memcpy(&fat16_part_start_lba, &fat16_buffer[0x1BE + i*16 + 0x08], 4); // LBA parttition start
            memcpy(&fat16_part_size     , &fat16_buffer[0x1BE + i*16 + 0x0C], 4); // sectors in partition

            // debug
            // printf("found FAT16 partition at index %d LBA %u with size %u sectors\n", i, fat16_part_start_lba, fat16_part_size);

            break;
        }
    }

    if(fat16_part_start_lba==0) { // not found
        return FAT16_NO_FAT16_PART;
    }

    if(!fat16_read_sectors(f16startlba, fat16_buffer_word, 1)) return FAT16_DISK_ERROR; 

    // bytes per sector check, should be 512
    memcpy(&bytes_per_sector, &fat16_buffer[0x000B], 2);
    if(bytes_per_sector!=512) {
        fat16_part_start_lba = 0;
        return FAT16_UNSUPPORTED;
    }

    memcpy(&reserved_sectors, &fat16_buffer[0x000E], 2);
    fat_copies = fat16_buffer[0x0010];
    memcpy(&sectors_per_fat, &fat16_buffer[0x0016], 2);
    fat16_sectors_per_cluster = fat16_buffer[0x000D];
    memcpy(&fat16_root_entries, &fat16_buffer[0x0011], 2);

    fat16_region = f16startlba + reserved_sectors;
    fat16_rootdir_start = fat16_region + (fat_copies * sectors_per_fat);
    fat16_data_lba = fat16_rootdir_start + ((fat16_root_entries*32) / 512); 

    fat16_current_dir = fat16_rootdir_start; // / as default

    // debug
    //printf("fat16_region: %u\nfat16_rootdir_start: %u\nfat16_data_lba: %u\n", fat16_region, fat16_rootdir_start, fat16_data_lba);

    uint8_t status = fat16_open_dir(0);
    if(status != 0) {
        return status;
    }

    return FAT16_SUCCESS;
}

uint8_t fat16_open_dir(uint16_t start_cluster) {
    if(f16startlba==0) return FAT16_NOT_INITIALIZED;

    if(start_cluster==0) { // root dir
        fat16_dir_clusters = 0;
        for(int i=0; i<(fat16_root_entries/16); i++) {
            fat16_dir_clusters_buf[i] = fat16_rootdir_start+i;
            fat16_dir_clusters++;
        }

        return FAT16_SUCCESS;
    }

    // load all dir clusters of folder
    fat16_dir_clusters_buf[0] = start_cluster;
    fat16_dir_clusters = 1;

    uint16_t cur_cluster = start_cluster; // current cluster in buffer
    uint32_t last_sector=0; // last LBA of read sector

    uint16_t count = 0;

    while(1) {
        uint32_t cluster_sector = fat16_region + ((cur_cluster*2) / 512);
        //printf("nextdirentry: cluster_sector = %u, cur_cluster = %u, count = %u, start_cluster=%u\n", cluster_sector, cur_cluster, count, start_cluster);
        if(last_sector != cluster_sector) {
            if(!fat16_read_sectors(cluster_sector, fat16_buffer_word, 1)) {
                return FAT16_DISK_ERROR;
            }
        }
        last_sector = cluster_sector; // we read that sector
        // get from buffer: (N * 2) % 512 or N % 256 in words
        cur_cluster = fat16_buffer_word[cur_cluster % 256];

        if(cur_cluster>=0xFFF8) break;
        fat16_dir_clusters_buf[fat16_dir_clusters] = cur_cluster;
        fat16_dir_clusters++;

        count++;
        if(count>=256) { // we are not reading clusters probably !
            return FAT16_UNKNOWN_DIR_ERROR;
        }
    }

    return FAT16_SUCCESS;
}

static bool fat16_search_for_entry(char *match, fat16_file_entry *out) {
    uint32_t sector_to_read;
    uint32_t current_sector_read=0; // sectors read from cluster
    bool is_root_dir;
    uint16_t cluster=0; //currently read cluster from dir fat, not to confuse size with sector

    if(fat16_dir_clusters_buf[0] == fat16_rootdir_start) {
        is_root_dir = true;
        sector_to_read = fat16_rootdir_start;
        //printf("nextdirentry: rootdir\n");
    } else {
        sector_to_read = fat16_data_lba + (fat16_dir_clusters_buf[cluster]-2)*fat16_sectors_per_cluster;
    }

    uint16_t total_i = 0;

    while(1) {
        // debug
        //printf("nextdirentry: cluster = %u, current_sector_read = %u, sector_to_read = %u, total_i=%u\n", cluster, current_sector_read, sector_to_read, total_i);
        if(!is_root_dir) {
            if(current_sector_read >= fat16_sectors_per_cluster) { // read all sectors of single cluster
                cluster++;
                if(cluster>fat16_dir_clusters) goto ls_end; // end of listing
                sector_to_read = fat16_data_lba + (fat16_dir_clusters_buf[cluster]-2)*fat16_sectors_per_cluster;
                current_sector_read = 0;
            }
        }

        if(!fat16_read_sectors(sector_to_read + current_sector_read, fat16_buffer_word, 1)) {
            return false; 
        }

        for(int e=0;e<16;e++) { // 16 entries per 512 byte sector
            memcpy((char*)out, &fat16_buffer[e*32], 32);

            if(out->filename[0]==0)  goto ls_end; // end of listing

            if(out->filename[0]==0x05) out->filename[0] = 0x5E;

            if(out->filename[0]!=0xE5 && !(out->attributes & 0x08)) { // entry
                // entry.attributes & 0x08 goto skip

                if(strncmp(match, (char*)&out[0], 11)==0) {
                    return true;
                }
            }

            
            total_i++;
            if(is_root_dir && total_i > fat16_root_entries) break; // on root dir, to break loop base from amount of entries
        } // end of FOR

        if(is_root_dir && total_i > fat16_root_entries) break;

        current_sector_read++;
        
    }

    ls_end:
    return false;
}




uint16_t fat16_current_dir_entry_i;
fat16_file_entry fat16_current_dir_entry;

bool fat16_next_dir_entry() {
    // this function is not very optimized, it will do useless reads each fetch

    uint32_t sector_to_read;
    uint32_t current_sector_read=0; // sectors read from cluster
    bool is_root_dir;
    uint16_t cluster=0; //currently read cluster from dir fat, not to confuse size with sector

    if(fat16_dir_clusters_buf[0] == fat16_rootdir_start) {
        is_root_dir = true;
        sector_to_read = fat16_rootdir_start;
        //printf("nextdirentry: rootdir\n");
    } else {
        sector_to_read = fat16_data_lba + (fat16_dir_clusters_buf[cluster]-2)*fat16_sectors_per_cluster;
    }

    uint16_t i = 0;
    uint16_t total_i = 0;

    while(1) {
        // debug
        //printf("nextdirentry: cluster = %u, current_sector_read = %u, sector_to_read = %u, total_i=%u\n", cluster, current_sector_read, sector_to_read, total_i);
        if(!is_root_dir) {
            if(current_sector_read >= fat16_sectors_per_cluster) { // read all sectors of single cluster
                cluster++;
                if(cluster>fat16_dir_clusters) goto ls_end; // end of listing
                sector_to_read = fat16_data_lba + (fat16_dir_clusters_buf[cluster]-2)*fat16_sectors_per_cluster;
                current_sector_read = 0;
            }
        }

        if(!fat16_read_sectors(sector_to_read + current_sector_read, fat16_buffer_word, 1)) {
            return true; 
        }

        for(int e=0;e<16;e++) { // 16 entries per 512 byte sector
            memcpy(&fat16_current_dir_entry, &fat16_buffer[e*32], 32);

            if(fat16_current_dir_entry.filename[0]==0)  goto ls_end; // end of listing

            if(fat16_current_dir_entry.filename[0]==0x05) fat16_current_dir_entry.filename[0] = 0x5E;

            if(fat16_current_dir_entry.filename[0]!=0xE5 && !(fat16_current_dir_entry.attributes & 0x08)) { // entry
                // entry.attributes & 0x08 goto skip

                if(i==fat16_current_dir_entry_i) {
                    fat16_current_dir_entry_i++;
                    return false;
                }
                i++;
            }

            
            total_i++;
            if(is_root_dir && total_i > fat16_root_entries) break; // on root dir, to break loop base from amount of entries
        } // end of FOR

        if(is_root_dir && total_i > fat16_root_entries) break;

        current_sector_read++;
        
    }

    ls_end:
    return true;
}

void fat16_get_dir_entry_name(char* name) {
    fat16_convert_from_fat_filename((char*)&fat16_current_dir_entry, name); // filename is at the beginning so we can paste it like this
    //memcpy(name, fat16_current_dir_entry.filename, 8);
}

bool fat16_get_dir_entry_isdir() {
    return (fat16_current_dir_entry.attributes & 0x10);
}

uint32_t fat16_get_dir_entry_size() {
    return fat16_current_dir_entry.file_size;
}

void fat16_dir_entry_reset_i() {
    fat16_current_dir_entry_i = 0;
}

void fat16_get_current_dir_name(char *name) {
    strncpy(name, fat16_cur_dir_name, 12);
}

uint8_t fat16_dir_cd(char *dir) {
    char dir_match[12];
    fat16_file_entry entry;

    if(strcmp(dir, "..")==0) {
        strcpy(dir_match,"..         ");
    } else {
        fat16_convert_to_fat_filename(dir, dir_match);
    }

    if(fat16_search_for_entry(dir_match, &entry)) {
        if(!(entry.attributes & 0x10)) {
            return FAT16_NOT_A_DIR;
        }

        //uint32_t start_addr = fat16_data_lba + ((entry.first_cluster_low * 2) / 512);
        
        uint8_t result = fat16_open_dir(entry.first_cluster_low);
        if(result!=0) {
            return result;
        }

        if(entry.first_cluster_low==0) {
            strcpy(fat16_cur_dir_name, "[ROOT]");
        } else {
            strncpy(fat16_cur_dir_name, (char*)&entry.filename, 8);
            fat16_cur_dir_name[8] = '\0';
        }

        return 0;
    } else {
        return FAT16_NO_SUCH_FILE_OR_DIR;
    }

}

uint16_t fat16_cfile_read_cluster;
uint16_t fat16_cfile_read_cluster_offset; // current read sector in current read cluster
uint32_t fat16_cfile_read_pos;
uint32_t fat16_cfile_filesize=0;
uint16_t fat16_cfile_in_sector_offset = 0;

uint16_t fat16_cfile_clusters[512]; // 1KB
uint16_t fat16_cfile_cluster_i; // amount




uint8_t fat16_open_file(char* filename) {
    char filename_fat16[12];
    fat16_file_entry entry;

    fat16_convert_to_fat_filename(filename, filename_fat16);

    if(fat16_search_for_entry(filename_fat16, &entry)) {

        if(entry.attributes & 0x10) {
            return FAT16_NOT_A_FILE; // this is a dir
        }

        // load all the stuff

        // load all dir clusters of folder
        fat16_cfile_clusters[0] = entry.first_cluster_low;
        fat16_cfile_cluster_i = 1;

        uint16_t cur_cluster = entry.first_cluster_low; // current cluster in buffer
        uint32_t last_sector=0; // last LBA of read sector

        uint16_t count = 0;

        while(1) {
            uint32_t cluster_sector = fat16_region + ((cur_cluster*2) / 512);
            //printf("fileentry: cluster_sector = %u, cur_cluster = %u, count = %u, start_cluster=%u\n", cluster_sector, cur_cluster, count, start_cluster);
            if(last_sector != cluster_sector) {
                if(!fat16_read_sectors(cluster_sector, fat16_buffer_word, 1)) {
                    return FAT16_DISK_ERROR;
                }
            }
            last_sector = cluster_sector; // we read that sector
            // get from buffer: (N * 2) % 512 or N % 256 in words
            cur_cluster = fat16_buffer_word[cur_cluster % 256];

            if(cur_cluster>=0xFFF8) break;
            fat16_cfile_clusters[fat16_cfile_cluster_i] = cur_cluster;
            fat16_cfile_cluster_i++;

            count++;
            if(count>=512) {
                return FAT16_FILE_TOO_BIG;
            }
        }

        fat16_cfile_read_cluster = 0;
        fat16_cfile_read_cluster_offset = 0;
        fat16_cfile_read_pos = 0;
        fat16_cfile_in_sector_offset = 0;

        fat16_cfile_filesize = entry.file_size;


        return FAT16_SUCCESS;
    } else {
        return FAT16_NO_SUCH_FILE_OR_DIR;
    }
    
}

// calculate current position to proper cluster & sector, read bytes from opened file, increase pos
uint8_t fat16_fread(uint8_t *buffer, uint32_t size) {
    if (fat16_cfile_read_pos >= fat16_cfile_filesize) {
        // Already at EOF
        return FAT16_SUCCESS;
    }

    // Calculate how many bytes we can actually read
    uint32_t bytes_to_read = size;
    if (fat16_cfile_read_pos + bytes_to_read > fat16_cfile_filesize) {
        bytes_to_read = fat16_cfile_filesize - fat16_cfile_read_pos;
    }

    uint32_t total_read = 0;
    while (total_read < bytes_to_read) {
        if (fat16_cfile_read_cluster >= fat16_cfile_cluster_i) {
            // No more clusters left (shouldn’t happen unless the FAT chain is broken)
            break;
        }

        // Calculate physical LBA to read from (for current cluster)
        uint16_t cluster_number = fat16_cfile_clusters[fat16_cfile_read_cluster];
        uint32_t cluster_lba = fat16_data_lba + (cluster_number - 2) * fat16_sectors_per_cluster;
        uint32_t sector_lba = cluster_lba + fat16_cfile_read_cluster_offset;

        // Read current sector
        if(!fat16_read_sectors(sector_lba, fat16_buffer_word, 1)) {
            return FAT16_DISK_ERROR; // read error
        }

        // Figure out how many bytes remain in this sector from our current offset
        uint32_t in_sector_left = 512 - fat16_cfile_in_sector_offset;
        uint32_t still_needed   = bytes_to_read - total_read;
        uint32_t can_copy       = (in_sector_left < still_needed) ? in_sector_left : still_needed;

        // Copy from our buffer to user buffer
        memcpy(buffer + total_read, &fat16_buffer[fat16_cfile_in_sector_offset], can_copy);

        // Advance file position
        fat16_cfile_read_pos         += can_copy;
        total_read                   += can_copy;
        fat16_cfile_in_sector_offset += can_copy;

        // If we’ve used up the current sector, move to the next
        if (fat16_cfile_in_sector_offset >= 512) {
            fat16_cfile_in_sector_offset = 0;
            fat16_cfile_read_cluster_offset++;

            // If we used up all sectors of the current cluster, move to the next cluster
            if (fat16_cfile_read_cluster_offset >= fat16_sectors_per_cluster) {
                fat16_cfile_read_cluster_offset = 0;
                fat16_cfile_read_cluster++;
            }
        }
        // Stop if we've read the requested amount
        if (total_read >= bytes_to_read) {
            break;
        }
    }
    return FAT16_SUCCESS; // Indicate normal completion
}
// seek
uint8_t fat16_fseek(uint32_t pos) {
    // If pos beyond EOF, clamp it
    if (pos > fat16_cfile_filesize) {
        pos = fat16_cfile_filesize;
    }

    // Store new file position
    fat16_cfile_read_pos = pos;

    // Calculate which cluster index that position falls in
    uint32_t cluster_index = pos / (512U * fat16_sectors_per_cluster);
    if (cluster_index >= fat16_cfile_cluster_i) {
        // Clamp to last cluster if pos is at end
        cluster_index = (fat16_cfile_cluster_i > 0) ? fat16_cfile_cluster_i - 1 : 0;
    }
    fat16_cfile_read_cluster = (uint16_t) cluster_index;

    // Sector offset within the chosen cluster
    fat16_cfile_read_cluster_offset = (uint16_t)((pos / 512U) % fat16_sectors_per_cluster);

    // Byte offset within the sector
    fat16_cfile_in_sector_offset = (uint16_t)(pos % 512U);

    return FAT16_SUCCESS;
}

uint32_t fat16_fsize() {
    return fat16_cfile_filesize;
}