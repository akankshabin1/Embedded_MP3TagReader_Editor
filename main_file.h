#ifndef MAINFILE_H
#define MAINFILE_H

#include <stdio.h>

// Status will be used in function return type 
typedef enum
{
    e_success, // default value = 0
    e_failure  // default value = 1
} Status;

typedef enum
{
    e_view,    //gcc  -v   -->view   = 0
    e_edit,     // gcc -e   --> edit    = 1
    e_help,    // gcc -d  --> help with ID3 tags   =2
    e_unsupported // not valid operation
} OperationType;

// structure for both VIEW and EDIT operations 
typedef struct _MP3Info
{
    char *mp3_fname;        // Original mp3 filename
    FILE *fptr_mp3;         // File pointer for original mp3
    
    char *temp_mp3_fname;   // Temp mp3 filename (for edit)
    FILE *temp_fptr_mp3;    // File pointer for temp mp3 (for edit)
    
    char *new_value;        // New value for tag content (for edit)
    char *tag_type;         // Tag type like -t, -a, -A, -m, -y, -c (for edit)

} MP3Info;

#endif