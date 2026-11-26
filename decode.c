#include <stdio.h>
#include <string.h>
#include "decode.h"

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if (strstr(argv[2], ".bmp") == NULL)
    {
        printf(".bmp file is not present\n");
        return e_failure;
    }

    printf(".bmp file is present\n");
    decInfo->src_image_fname = argv[2];

    if (argv[3] == NULL)
    {
        printf("Output file name not mentioned. Using default: decode\n");
        strcpy(decInfo->secret_fname, "decode");
        decInfo->output_file_provided = 0;
    }
    else
    {
        if (strlen(argv[3]) >= sizeof(decInfo->secret_fname) - MAX_FILE_SUFFIX)
        {
            printf("Output file name is too long\n");
            return e_failure;
        }
        printf("Output file name provided: %s\n", argv[3]);
        strcpy(decInfo->secret_fname, argv[3]);
        decInfo->output_file_provided = 1;
    }
    return e_success;
}

Status open_files_decode(DecodeInfo *decInfo)
{
    decInfo->fptr_src_image = fopen(decInfo->src_image_fname, "rb");
    if (decInfo->fptr_src_image == NULL)
    {
        perror("Opening Stego Image");
        return e_failure;
    }
    printf("Stego image opened successfully\n");
    return e_success;
}

Status skip_bmp_header(FILE *fptr_stego_image)
{
    char arr[54];
    if (fread(arr, 1, 54, fptr_stego_image) != 54)
    {
        printf("ERROR: Unable to read BMP header\n");
        return e_failure;
    }
    return e_success;
}

Status read_magic_string_from_user(DecodeInfo *decInfo)
{
    printf("Enter the Magic String used during encoding\n");
    if (scanf(" %19[^\n]", decInfo->magic) != 1)
    {
        printf("ERROR: Failed to read magic string from user\n");
        return e_failure;
    }
    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    int extn_size;

    if (open_files_decode(decInfo) == e_failure)
    {
        printf("Failed  to open the files\n");
        return e_failure;
    }

    if(skip_bmp_header(decInfo->fptr_src_image) == e_failure)
    {
        printf("Failed to skip the header files\n");
        return e_failure;
    }

    if(read_magic_string_from_user(decInfo) == e_failure)
    {
        printf("Failed to read the magic string from the user\n");
        return e_failure;
    }

    if(decode_magic_string(decInfo->magic, decInfo) == e_failure)
    {
        printf("Failed to decoded the magic string\n");
        return e_failure;
    }

    if(decode_secret_file_extn_size(decInfo, &extn_size) == e_failure)
    {
        printf("Failed to decode the secret file extn size\n");
        return e_failure;
    }

    if(decode_secret_file_extn(extn_size, decInfo) == e_failure)
    {
        printf("Failed to decode secret file extension\n");
        return e_failure;
    }

    if (!decInfo->output_file_provided)
    strcat(decInfo->secret_fname, decInfo->extn_secret_file);
    printf("Extension decoded: %s\n", decInfo->extn_secret_file);

    if (open_secret_file_decode(decInfo) == e_failure)
    {
        printf("Failed to open the secret file\n");
        return e_failure;
    }

    if(decode_secret_file_size(decInfo) == e_failure)
    {
        printf("Failed to decode the secret file size\n");
        return e_failure;
    }

    if(decode_secret_file_data(decInfo) == e_failure)
    {
        printf("Failed to decoded the secret data\n");
        return e_failure;
    }
    printf("Secret file decoded successfully as %s\n", decInfo->secret_fname);

    fclose_files_decode(decInfo);

    return e_success;
}

Status decode_magic_string(char *magic, DecodeInfo *decInfo)
{
    char arr[32];
    char expected_magic[20];

    if (fread(arr, 1, 32, decInfo->fptr_src_image) != 32)
    {
        printf("Error reading magic string size from stego image\n");
        return e_failure;
    }

    int size = decode_int_from_lsb(arr);
    if (size < 0 || size >= (int)sizeof(expected_magic))
    {
        printf("ERROR: Invalid magic string size in stego image\n");
        return e_failure;
    }

    if (decode_string_from_image(expected_magic, size, decInfo->fptr_src_image) == e_failure)
        return e_failure;

    expected_magic[size] = '\0';
    if (strcmp(expected_magic, magic) != 0)
    {
        printf("ERROR: Magic string mismatch - not a valid stego image\n");
        return e_failure;
    }

    printf("Magic String Verified\n");
    return e_success;
}

Status decode_string_from_image(char *str, int size, FILE *fptr_stego_image)
{
    for (int i = 0; i < size; i++)
    {
        char arr[8];
        if (fread(arr, 1, sizeof(arr), fptr_stego_image) != sizeof(arr))
        {
            printf("Error reading data from stego image\n");
            return e_failure;
        }
        str[i] = decode_char_from_image(arr);
    }
    return e_success;
}

char decode_char_from_image(char *image_buffer)
{
    char data = 0;
    for (int i = 0; i < 8; i++)
        data = data | (image_buffer[i] & 1) << i;
    
    return data;
}

int decode_int_from_lsb(char *image_buffer)
{
    int data = 0;
    for (int i = 0; i < 32; i++)
        data = data | (image_buffer[i] & 1) << i;
    
    return data;
}

Status decode_secret_file_extn_size(DecodeInfo *decInfo, int *size)
{
    char arr[32];
    if (fread(arr, 1, sizeof(arr), decInfo->fptr_src_image) != sizeof(arr))
    {
        printf("Error reading extension size from stego image\n");
        return e_failure;
    }

    *size = decode_int_from_lsb(arr);
    return e_success;
}

Status decode_secret_file_extn(int size, DecodeInfo *decInfo)
{
    if (size < 0 || size >= (int)sizeof(decInfo->extn_secret_file))
    {
        printf("ERROR: Invalid extension size in stego image\n");
        return e_failure;
    }

    if (decode_string_from_image(decInfo->extn_secret_file, size, decInfo->fptr_src_image) == e_failure)
        return e_failure;

    decInfo->extn_secret_file[size] = '\0';
    return e_success;
}

Status open_secret_file_decode(DecodeInfo *decInfo)
{
    decInfo->fptr_secret = fopen(decInfo->secret_fname, "wb");
    if (decInfo->fptr_secret == NULL)
    {
        perror("Opening Output File");
        return e_failure;
    }
    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    char arr[32];
    if (fread(arr, 1, sizeof(arr), decInfo->fptr_src_image) != sizeof(arr))
    {
        printf("Error reading secret file size from stego image\n");
        return e_failure;
    }
    decInfo->size_secret_file = decode_int_from_lsb(arr);
    if (decInfo->size_secret_file < 0)
    {
        printf("ERROR: Invalid secret file size in stego image\n");
        return e_failure;
    }
    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char arr[8];
    for (long i = 0; i < decInfo->size_secret_file; i++)
    {
        if (fread(arr, 1, sizeof(arr), decInfo->fptr_src_image) != sizeof(arr))
        {
            printf("Error reading secret data from stego image\n");
            return e_failure;
        }

        char ch = decode_char_from_image(arr);
        if (fwrite(&ch, 1, 1, decInfo->fptr_secret) != 1)
        {
            printf("Error writing decoded secret data\n");
            return e_failure;
        }
    }
    return e_success;
}

void fclose_files_decode(DecodeInfo *decInfo)
{
    if (decInfo->fptr_src_image != NULL)
        fclose(decInfo->fptr_src_image);
    if (decInfo->fptr_secret != NULL)
        fclose(decInfo->fptr_secret);
}