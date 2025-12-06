#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "edit.h"
#include "view.h"

// Tag mapping: CLA input to ID3 tag names
// -t = TIT2 (Title)
// -a = TPE1 (Artist)
// -A = TALB (Album)
// -m = TCON (Genre/Content)
// -y = TYER (Year)
// -c = TCOM (Comments)

// Main edit function - entry point for edit operation
Status do_mp3_edit(char *argv[], MP3Info *mp3Info)
{
    char target_tag_name[5]; // to store tag name like "TIT2"
    // 1: Validate CLA input
    if (Read_and_validate_CLA_editmp3(argv, mp3Info) == e_failure)
    {
        return e_failure;
    }
    // 2: Open source mp3 and temp.mp3 files
    if (open_files_edit(mp3Info) == e_failure)
    {
        return e_failure;
    }
    // 3: Copy ID3 header (10 bytes) from source to temp
    if (copy_header(mp3Info) == e_failure)
    {
        close_files(mp3Info);
        return e_failure;
    }
    // 4: Get the tag name corresponding to CLA input (e.g., -t → "TIT2")
    strcpy(target_tag_name, get_tag_name(mp3Info->tag_type));
    if (strcmp(target_tag_name, "") == 0)
    {
        printf("ERROR: Invalid tag type\n");
        close_files(mp3Info);
        return e_failure;
    }
    // 5: Process tags - read from source, modify target, copy to temp
    if (read_and_edit_tags(mp3Info, target_tag_name) == e_failure)
    {
        close_files(mp3Info);
        return e_failure;
    }
    // 6: Close both source and temp files before copying
    if (mp3Info->fptr_mp3 != NULL)
    {
        fclose(mp3Info->fptr_mp3);
        mp3Info->fptr_mp3 = NULL;
    }
    if (mp3Info->temp_fptr_mp3 != NULL)
    {
        fclose(mp3Info->temp_fptr_mp3);
        mp3Info->temp_fptr_mp3 = NULL;
    }
    // 7: Copy temp back to original
    if (copy_temp_to_original(mp3Info) == e_failure)
    {
        return e_failure;
    }
    printf("\n------- MP3 TAG MODIFIED ---------\n");
    printf("Tag Modified :  %s\n", get_CLA_tag_display_name(target_tag_name));
    printf("New Value    :  %s\n", mp3Info->new_value);
    // printf("File        : %s\n", mp3Info->mp3_fname);
    // printf("----------------------------------\n\n");
    return e_success;
}

/* Validate command line arguments for edit operation
 * argv[2] = tag type (-t/-a/-A/-m/-y/-c)
 * argv[3] = new value for the tag
 * argv[4] = mp3 filename
 */
Status Read_and_validate_CLA_editmp3(char *argv[], MP3Info *mp3Info)
{
    char *tag_type = argv[2];  // -t, -a, -A, -m, -y, or -c
    char *new_value = argv[3]; // new tag content
    char *fname = argv[4];     // .mp3 file

    // Validate tag type
    if (strcmp(tag_type, "-t") != 0 && strcmp(tag_type, "-a") != 0 && strcmp(tag_type, "-A") != 0 && strcmp(tag_type, "-m") != 0 && strcmp(tag_type, "-y") != 0 && strcmp(tag_type, "-c") != 0)
    {
        printf("ERROR: Invalid tag type. Use  -t/-a/-A/-m/-y/-c  only.\n");
        return e_failure;
    }
    // filename cannot start with dot
    if (fname[0] == '.')
    {
        printf("ERROR: Filename cannot start with dot.\n");
        return e_failure;
    }
    // checking for no spaces
    for (int i = 0; fname[i] != '\0'; i++)
    {
        if (fname[i] == ' ')
        {
            printf("ERROR: Filename cannot contain spaces.\n");
            return e_failure;
        }
    }
    // checking for exactly one dot required
    int dot_count = 0;
    for (int i = 0; fname[i] != '\0'; i++)
    {
        if (fname[i] == '.')
            dot_count++;
    }
    if (dot_count != 1)
    {
        printf("ERROR: Invalid extension. Must have exactly one dot.\n");
        return e_failure;
    }
    // extension must be only .mp3
    int len = strlen(fname);
    if (len < 4 || strcmp(&fname[len - 4], ".mp3") != 0)
    {
        printf("ERROR: File must have .mp3 extension.\n");
        return e_failure;
    }
    // Storing values in mp3Info structure
    mp3Info->tag_type = tag_type;
    mp3Info->new_value = new_value;
    mp3Info->mp3_fname = fname;
    mp3Info->temp_mp3_fname = TEMP_FILENAME;
    return e_success;
}
// Open source mp3 file in read mode and temp.mp3 in write mode
Status open_files_edit(MP3Info *mp3Info)
{
    // Open source mp3 file in read mode
    mp3Info->fptr_mp3 = fopen(mp3Info->mp3_fname, "rb");
    if (mp3Info->fptr_mp3 == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", mp3Info->mp3_fname);
        return e_failure;
    }
    // Open temp.mp3 file 'w' mod
    mp3Info->temp_fptr_mp3 = fopen(mp3Info->temp_mp3_fname, "wb");
    if (mp3Info->temp_fptr_mp3 == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", mp3Info->temp_mp3_fname);
        fclose(mp3Info->fptr_mp3);
        return e_failure;
    }

    return e_success;
}
// Copy first 10 bytes (ID3 header) from source to temp file
Status copy_header(MP3Info *mp3Info)
{
    unsigned char header[10];  //buffer

    rewind(mp3Info->fptr_mp3);  //file pointer to the starting of file
    // Read 10 bytes = 3 bytes "ID3" + 7 bytes
    if (fread(header, 1, 10, mp3Info->fptr_mp3) != 10)  //size, count
    {
        printf("ERROR: Cannot read header from source file\n");
        return e_failure;
    }
    // Write 10 bytes to temp file
    if (fwrite(header, 1, 10, mp3Info->temp_fptr_mp3) != 10)   //size, count
    {
        printf("ERROR: Cannot write header to temp file\n");
        return e_failure;
    }

    return e_success;
}

//    Get tag name corresponding to tag type from CLA
//  -t → TIT2,   -a → TPE1,   -A → TALB,   -m → TCON,   -y → TYER,   -c → TCOM

char *get_tag_name(char *tag_type)
{
    static char tag_name[5];

    if (strcmp(tag_type, "-t") == 0)
        strcpy(tag_name, "TIT2");
    else if (strcmp(tag_type, "-a") == 0)
        strcpy(tag_name, "TPE1");
    else if (strcmp(tag_type, "-A") == 0)
        strcpy(tag_name, "TALB");
    else if (strcmp(tag_type, "-m") == 0)
        strcpy(tag_name, "TCON");
    else if (strcmp(tag_type, "-y") == 0)
        strcpy(tag_name, "TYER");
    else if (strcmp(tag_type, "-c") == 0)
        strcpy(tag_name, "TCOM");
    else
        strcpy(tag_name, "");

    return tag_name;
}

// Get display name for tag (for user messages)
//   TIT2 → "Title", TPE1 → "Artist", etc
char *get_CLA_tag_display_name(char *tag_name)
{
    static char display_name[20];

    if (strcmp(tag_name, "TIT2") == 0)
        strcpy(display_name, "Title");
    else if (strcmp(tag_name, "TPE1") == 0)
        strcpy(display_name, "Artist");
    else if (strcmp(tag_name, "TALB") == 0)
        strcpy(display_name, "Album");
    else if (strcmp(tag_name, "TCON") == 0)
        strcpy(display_name, "Genre");
    else if (strcmp(tag_name, "TYER") == 0)
        strcpy(display_name, "Year");
    else if (strcmp(tag_name, "TCOM") == 0)
        strcpy(display_name, "Comments");
    else
        strcpy(display_name, "Unknown");

    return display_name;
}

// Main loop to process tags: read one by one, modify target, copy others as is it
Status read_and_edit_tags(MP3Info *mp3Info, char *target_tag_name)  //target_tag_name => which frame to modify
{
    char tag[5] = {0};           // 4-byte tag + null terminator
    unsigned char size_bytes[4]; // 4 bytes => size in big-endian
    unsigned char flags[2];      // 2 bytes flags for frame
    uint32_t frame_size;   
    unsigned char buffer[4096];  // Fixed buffer for copying tag content
    int tag_found = 0;           // flag to check if required tag was found

    while (fread(tag, 1, 4, mp3Info->fptr_mp3) == 4)
    {
        // If tag is null (0x00000000), we've reached end of tags
        if (tag[0] == 0)
        {
            fwrite(tag, 1, 4, mp3Info->temp_fptr_mp3);
            break;
        }

        // Read size (4 bytes big-endian)
        if (fread(size_bytes, 1, 4, mp3Info->fptr_mp3) != 4)
            break;

        // Read flags (2 bytes for ID3v2 frame flags)
        if (fread(flags, 1, 2, mp3Info->fptr_mp3) != 2)
            break;

        frame_size = big_endian_to_int(size_bytes);  //content size in little-endian form

        // Check if this is the target tag
        if (strcmp(tag, target_tag_name) == 0)
        {
            // This is the tag to modify
            tag_found = 1;

            // Read original content to get encoding byte and preserve encoding format
            if (fread(buffer, 1, frame_size, mp3Info->fptr_mp3) != frame_size)
                break;

            unsigned char encoding = (unsigned char)buffer[0];

            // Calculate new size based on encoding
            uint32_t new_size;

            if (encoding == 0 || encoding == 3)
            {
                // 1 byte encoding + text length
                new_size = 1 + strlen(mp3Info->new_value);
            }
            else if (encoding == 1)
            {
                // UTF-16 with BOM: 1 byte encoding + 2 bytes BOM + (text_length * 2)
                new_size = 1 + 2 + (strlen(mp3Info->new_value) * 2);
            }
            else
            {
                // Unknown encoding, use default
                new_size = 1 + strlen(mp3Info->new_value);
            }

            // Convert new size little-endian to big-endian
            unsigned char new_size_bytes[4];
            int_to_big_endian(new_size, new_size_bytes);

            // Write tag, new size, and flags
            fwrite(tag, 1, 4, mp3Info->temp_fptr_mp3);
            fwrite(new_size_bytes, 1, 4, mp3Info->temp_fptr_mp3);
            fwrite(flags, 1, 2, mp3Info->temp_fptr_mp3);

            // Write encoding byte (keep original encoding)
            fwrite(&encoding, 1, 1, mp3Info->temp_fptr_mp3);

            // Write content based on encoding
            if (encoding == 1)
            {
                // UTF-16 with BOM
                unsigned char bom[2] = {0xFF, 0xFE}; // UTF-16 LE BOM
                fwrite(bom, 1, 2, mp3Info->temp_fptr_mp3);

                // Write text in UTF-16 LE (each character is 2 bytes: char + 0x00)
                for (int i = 0; mp3Info->new_value[i] != '\0'; i++)
                {
                    unsigned char ch = (unsigned char)mp3Info->new_value[i];
                    fwrite(&ch, 1, 1, mp3Info->temp_fptr_mp3);
                    unsigned char null_byte = 0x00;
                    fwrite(&null_byte, 1, 1, mp3Info->temp_fptr_mp3);
                }
                fflush(mp3Info->temp_fptr_mp3);
            }
            else
            {
                // ISO-8859-1 or UTF-8: write as-is
                fwrite(mp3Info->new_value, 1, strlen(mp3Info->new_value), mp3Info->temp_fptr_mp3);
                fflush(mp3Info->temp_fptr_mp3);
            }
        }
        else
        {
            // Copy tag as-is
            fwrite(tag, 1, 4, mp3Info->temp_fptr_mp3);
            fwrite(size_bytes, 1, 4, mp3Info->temp_fptr_mp3);
            fwrite(flags, 1, 2, mp3Info->temp_fptr_mp3);

            // Copy tag content using fixed buffer
            size_t bytes_to_read = frame_size;
            while (bytes_to_read > 0)
            {
                size_t read_size = (bytes_to_read < sizeof(buffer)) ? bytes_to_read : sizeof(buffer);
                size_t bytes_read = fread(buffer, 1, read_size, mp3Info->fptr_mp3);
                if (bytes_read == 0)
                    break;
                fwrite(buffer, 1, bytes_read, mp3Info->temp_fptr_mp3);
                bytes_to_read -= bytes_read;
            }
        }
    }  ///  end of while loop

    if (!tag_found)
    {
        printf("ERROR: Target tag %s not found in MP3 file\n", target_tag_name);
        return e_failure;
    }

    // Copy remaining data (if any) from Dassehra.mp3 to temp.mp3
    unsigned char remaining_buffer[1024];   //Temporary storage for original file data
    size_t bytes_read;
    while ((bytes_read = fread(remaining_buffer, 1, sizeof(remaining_buffer), mp3Info->fptr_mp3)) > 0)   // while( bytes_read > 0)
    {
        fwrite(remaining_buffer, 1, bytes_read, mp3Info->temp_fptr_mp3);
    }

    return e_success;
}

// Copying temp.mp3 back to original mp3 file
Status copy_temp_to_original(MP3Info *mp3Info)
{
    FILE *temp_read_fptr = fopen(mp3Info->temp_mp3_fname, "rb");
    if (temp_read_fptr == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Cannot open temp file for reading\n");
        return e_failure;
    }

    // Opening original file in w mode to overwrite --> w mode = clear content
    FILE *original_write_fptr = fopen(mp3Info->mp3_fname, "wb");
    if (original_write_fptr == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Cannot open original file for writing\n");
        fclose(temp_read_fptr);
        return e_failure;
    }

    // Copying byte by byte from temp to original
    unsigned char buffer[1024];
    size_t bytes_read;
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), temp_read_fptr)) > 0)    // while ( bytes_read > 0)
    {
        if (fwrite(buffer, 1, bytes_read, original_write_fptr) != bytes_read)
        {
            printf("ERROR: Failed to write to original file\n");
            fclose(temp_read_fptr);
            fclose(original_write_fptr);
            return e_failure;
        }
    }

    fclose(temp_read_fptr);
    fclose(original_write_fptr);

    // Deleting temp file
    if (remove(mp3Info->temp_mp3_fname) != 0)
    {
        perror("remove");
        printf("WARNING: Could not delete temp file\n");
    }

    return e_success;
}

// Closing all the file (pointers)
void close_files(MP3Info *mp3Info)
{
    if (mp3Info->fptr_mp3 != NULL)
    {
        fclose(mp3Info->fptr_mp3);
        mp3Info->fptr_mp3 = NULL;
    }

    if (mp3Info->temp_fptr_mp3 != NULL)
    {
        fclose(mp3Info->temp_fptr_mp3);
        mp3Info->temp_fptr_mp3 = NULL;
    }
}
