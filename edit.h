#ifndef EDIT_H
#define EDIT_H

#include <stdio.h>
#include <stdint.h>
#include "main_file.h"

#define TEMP_FILENAME "temp.mp3"
#define TAG_SIZE 4          // 4 bytes for tag (TIT2, TPE1, etc)
#define SIZE_FIELD 4        // 4 bytes for size of tag content
#define FLAGS_FIELD 3       // 3 bytes for flags
#define ENCODING_BYTE 1     // 1 byte for encoding

// Main edit function - entry point for edit operation
Status do_mp3_edit(char *argv[], MP3Info *mp3Info);

// Validate CLA input for edit operation
// argv[2] = tag type (-t/-a/-A/-m/-y/-c)
// argv[3] = new value for tag content
// argv[4] = mp3 filename
Status Read_and_validate_CLA_editmp3(char *argv[], MP3Info *mp3Info);

// Open source mp3 file in read mode and temp.mp3 in write mode 
Status open_files_edit(MP3Info *mp3Info);

// Copy first 10 bytes (ID3 header) from source to temp file 
Status copy_header(MP3Info *mp3Info);

// Get tag name corresponding to tag type from CLA
// -t = TIT2, -a = TPE1, -A = TALB, -m = TCON, -y = TYER, -c = TCOM
char* get_tag_name(char *tag_type);

// Get display name for tag (for user messages) TIT2 → "Title", TPE1 → "Artist", etc
char* get_CLA_tag_display_name(char *tag_name);

// Reads tags one by one, modifies target tag, copies others as-is
Status read_and_edit_tags(MP3Info *mp3Info, char *target_tag_name);

// Copy temp.mp3 back to original mp3 file
Status copy_temp_to_original(MP3Info *mp3Info);

// Close all open file pointers
void close_files(MP3Info *mp3Info);

#endif