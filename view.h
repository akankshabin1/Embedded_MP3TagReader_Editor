#ifndef VIEW_H
#define VIEW_H

#include <stdio.h>
#include "main_file.h"

#define FRAME_COUNT 6

// Functions used for VIEW
Status Read_and_validate_for_view(char *argv[], MP3Info *mp3Info);
Status view_mp3_file(MP3Info *mp3Info);
Status Check_the_ID3_tag(FILE *fp);
Status Read_and_print_tag(FILE *fp);

// Endian conversion functions (for content size => both view and edit)
uint32_t big_endian_to_int(unsigned char b[4]);
void int_to_big_endian(uint32_t num, unsigned char b[4]);

#endif