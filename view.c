#include <stdio.h>
#include <string.h>
#include <stdint.h> // for uint32_t
#include <stdlib.h>
#include "view.h"

// Frame Headers that we want to extract
const char *target_frames[FRAME_COUNT] = {
    "TIT2", // Title
    "TPE1", // Artist
    "TALB", // Album
    "TYER", // Year
    "TCON", // Genre
    "TCOM"  // Comments
};

// Main VIEW function used by main.c
Status view_mp3_file(MP3Info *mp3Info)
{
    FILE *fp = fopen(mp3Info->mp3_fname, "rb");
    if (!fp)
    {
        perror("fopen");
        return e_failure;
    }

    if (Check_the_ID3_tag(fp) == e_failure)
    {
        fclose(fp);
        return e_failure;
    }

    Read_and_print_tag(fp);
    fclose(fp);

    return e_success;
}

// Convert 4 bytes big-endian to little-endian for content size 
uint32_t big_endian_to_int(unsigned char b[4])
{
    return ((b[0] << 24) | (b[1] << 16) | (b[2] << 8) | b[3]);
}

// Convert integer => 4 bytes little-endian to big-endian to store back to mp3 file
void int_to_big_endian(uint32_t num, unsigned char b[4])
{
    b[0] = (num >> 24) & 0xFF;
    b[1] = (num >> 16) & 0xFF;
    b[2] = (num >> 8) & 0xFF;
    b[3] = num & 0xFF;
}

// Validate filename for view
Status Read_and_validate_for_view(char *argv[], MP3Info *mp3Info)
{
    char *fname = argv[2]; // .mp3 file

    if (fname[0] == '.')
    {
        printf("ERROR: Filename cannot start with dot.\n");
        return e_failure;
    }
    // No spaces allowed btw file name
    for (int i = 0; fname[i] != '\0'; i++)
    {
        if (fname[i] == ' ')
        {
            printf("ERROR: Filename cannot contain spaces.\n");
            return e_failure;
        }
    }
    // Ensure exactly one dot
    int count = 0;
    for (int i = 0; fname[i] != '\0'; i++)
        if (fname[i] == '.')
            count++;

    if (count != 1) // zero or multiple dots
    {
        printf("ERROR: Invalid extension. Must be .mp3\n");
        return e_failure;
    }

    mp3Info->mp3_fname = fname;
    return e_success;
}

// Read "ID3" tag and skip header (ID3v2.3)
Status Check_the_ID3_tag(FILE *fp)
{
    char header[3]; // buffer to store ID3 Tag

    if (fread(header, 1, 3, fp) != 3) // reading 3 bytes
        return e_failure;

    if (strncmp(header, "ID3", 3) != 0)
    {
        printf("ERROR: No ID3 tag found in file.\n");
        return e_failure;
    }

    fseek(fp, 3, SEEK_CUR); // Skip version (2 bytes) + flags (1 byte)
    fseek(fp, 4, SEEK_CUR); // Skip tag size (4 bytes synchsafe)

    return e_success;
}

int is_target_frame(const char tag[4]) // Returns 1 if tag is one of 6 desired frames
{
    for (int i = 0; i < FRAME_COUNT; i++)
    {
        if (strncmp(tag, target_frames[i], 4) == 0)
            return 1;
    }
    return 0;
}

// Read and display only 6 required Header frame contents
Status Read_and_print_tag(FILE *fp)
{
    char tag[5] = {0}; // ID3 frame ID = 4 characters + 1 '\0'
    unsigned char size_bytes[4];
    uint32_t frame_size;
    unsigned char data[4096]; // Fixed buffer instead of dynamic allocation

    printf("-------------------- MP3 TAG DETAILS -------------------\n");

    while (fread(tag, 1, 4, fp) == 4)
    {
        // reaching (end of frames)
        if (tag[0] == 0)
            break;

        if (fread(size_bytes, 1, 4, fp) != 4) // Read frame size (4 bytes big-endian)
            break;

        frame_size = big_endian_to_int(size_bytes);

        fseek(fp, 2, SEEK_CUR); // Skip 2 flag bytes

        if (!is_target_frame(tag)) // Skip unknown frames
        {
            fseek(fp, frame_size, SEEK_CUR);
            continue;
        }

        // Read frame content / data
        // Limit frame_size to buffer capacity (4096 bytes)
        uint32_t read_size = (frame_size > sizeof(data)) ? sizeof(data) : frame_size;
        if (fread(data, 1, read_size, fp) != read_size)
            break;
        
        // Skip remaining bytes if frame is larger than buffer
        if (frame_size > sizeof(data))
            fseek(fp, frame_size - read_size, SEEK_CUR);

        // Get encoding byte (first byte)
        unsigned char encoding = data[0];

        // Handle different encodings
        unsigned char *text = data + 1;        // Skip encoding byte
        uint32_t text_length = read_size - 1;  // Length excluding encoding byte

        char temp[512] = {0}; // Temporary buffer for UTF-16 decoded text

        // If encoding is 1 (UTF-16 with BOM), skip BOM and decode
        if (encoding == 1 && text_length >= 2)
        {
            // UTF-16 with BOM - skip the BOM (0xFF 0xFE or 0xFE 0xFF)
            text = data + 3; // Skip encoding byte (1) + BOM (2)
            text_length = read_size - 3;

            // For UTF-16, print only the readable ASCII characters
            // (skip null bytes between characters)
            int temp_idx = 0;
            for (uint32_t i = 0; i < text_length && temp_idx < 511; i += 2)
            {
                if (text[i] != 0) // Skip null bytes
                {
                    temp[temp_idx++] = text[i];
                }
            }
            text = (unsigned char *)temp;
            text_length = temp_idx;
        }
        else if (encoding == 0 || encoding == 3)
        {
            // ISO-8859-1 or UTF-8 - use as-is
            // Copy to temp buffer to ensure we can print with length limit
            strncpy(temp, (char *)text, text_length);
            text = (unsigned char *)temp;
        }

        // Display based on tag
        if (strcmp(tag, "TIT2") == 0)
            printf("Title       : %.*s\n", (int)text_length, (char *)text);
        else if (strcmp(tag, "TPE1") == 0)
            printf("Artist      : %.*s\n", (int)text_length, (char *)text);
        else if (strcmp(tag, "TALB") == 0)
            printf("Album       : %.*s\n", (int)text_length, (char *)text);
        else if (strcmp(tag, "TYER") == 0)
            printf("Year        : %.*s\n", (int)text_length, (char *)text);
        else if (strcmp(tag, "TCON") == 0)
            printf("Genre       : %.*s\n", (int)text_length, (char *)text);
        else if (strcmp(tag, "TCOM") == 0)
            printf("Comments    : %.*s\n", (int)text_length, (char *)text);
    } // end of while loop

    printf("------------------------------------------------------\n");
    return e_success;
}

/*
switch case in C only works with: int, char ,enum
It does NOT work with: strings (char *) ,arrays ,pointers, structures
array of chars, not a single integer.
switch(tag) is illegal

*/