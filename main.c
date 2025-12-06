#include <stdio.h>
#include <stdlib.h> //exit (0)
#include <string.h> //strcmp

#include "main_file.h"
#include "edit.h"
#include "view.h"

OperationType check_operation_type(char *argv[]) // DONE
{
    if (strcmp(argv[1], "-e") == 0)
    {
        return e_edit; // 1
    }
    else if (strcmp(argv[1], "-v") == 0)
    {
        return e_view; // 0
    }
    else if (strcmp(argv[1], "--help") == 0)
    {
        return e_help; // 2
    }
    else
    {
        return e_unsupported; // not valid operation
    }
}

int main(int argc, char *argv[])
{
    MP3Info mp3Info;

    if (argc <= 1) // DONE
    {
        printf("\nERROR: %s is Invalid Argument", argv[0]);
        printf("USAGE: \n");
        printf("To view pass: ./a.out  -v  mp3filename\nTo edit pass: ./a.out  -e  -t/-a/-A/-m/-y/-c  new_text  mp3filename\nTo get help pass: ./a.out  --help\n\n");
        return 1;
    }

    int ret = check_operation_type(argv);

    if (ret == 0) // ..........................VIEW
    {
        if (argc == 3) // a.out  -v  file.mp3
        {
            int return_view = Read_and_validate_for_view(argv, &mp3Info);
            if (return_view == e_failure)
            {
                printf("\t CAN'T VIEW MP3 DETAILS\n");
                return 1;
            }
            return_view = view_mp3_file(&mp3Info);
            if (return_view == e_success)
            {
                printf("\tDETAILS DISPLAYED SUCCESSFULLY\n\n");
            }
            else
            {
                printf("\t CAN'T VIEW MP3 DETAILS\n");
            }
        }
        else
        {
            printf("Minimum 2 arguments required for viewing mp3 file details.\n");
        }
    }
    else if (ret == 1) // EDIT.............................................
    {
        if (argc == 5) // a.out -e -t/-a/-A/-m/-y/-c new_value file.mp3
        {
            int return_edit = do_mp3_edit(argv, &mp3Info);
            if (return_edit == e_success)
            {
                printf("\tMP3 TAG EDITED SUCCESSFULLY\n");
            }
            else
            {
                printf("\tFAILED TO EDIT MP3 TAG\n");
            }
        }
        else
        {
            printf("ERROR: Invalid number of arguments for edit operation.\n");
            printf("USAGE: ./a.out -e -t/-a/-A/-m/-y/-c new_value mp3filename\n");
        }
    }
    else if (ret == 2) // HELP   //DONE
    {
        if (argc == 2) // a.out  --help
        {
            if (strcmp(argv[1], "--help") == 0)
            {
                printf("\n --------- HELP MENU -------------- \n\n");
                printf("   1.   -v  to view MP3 File Contents\n");
                printf("   2.   -e  to edit MP3 File Contents\n");
                printf("\t-t  to edit Song Title \n\t-a  to edit Artist Name \n\t-A  to edit Album Name \n\t-y  to edit Year \n\t-m  to edit Contents \n\t-c  to edit comments\n\n");
                
            }
            return e_failure;
        }
    }
    else
    {
        printf("\nERROR: %s is Invalid Argument", argv[0]);
        printf("USAGE: \n");
        printf("To view pass: ./a.out  -v  mp3filename\n");
        printf("To edit pass: ./a.out  -e  -t/-a/-A/-m/-y/-c  new_text  mp3filename\n");
        printf("To get help pass: ./a.out  --help\n\n");
        return e_failure;
    }
    return e_failure;
}