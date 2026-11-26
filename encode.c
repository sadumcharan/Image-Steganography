#include <stdio.h>
#include<string.h>
#include "encode.h"
#include "types.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */


Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    if(strstr(argv[2],".bmp") != NULL)
    {
        printf(".bmp file is present\n");
        encInfo->src_image_fname = argv[2];
    }
    else
    {
        printf(".bmp file is not present\n");
        return e_failure;
    }

    char *extn = strrchr(argv[3], '.');
    if(extn != NULL && strcmp(extn, ".txt") == 0)
    {
        printf(".txt file is present\n");
        encInfo->secret_fname = argv[3];
        strcpy(encInfo->extn_secret_file, extn);
    }
    else
    {
        printf(".txt file is not present\n");
        return e_failure;
    }

    if(argv[4] == NULL) 
    {
        printf("Output File not mentioned. Creating steged_img.bmp as default\n");
        encInfo->stego_image_fname = "steged_img.bmp";
    }
    else if(strstr(argv[4],".bmp"))
    {
        encInfo->stego_image_fname = argv[4];
        printf("File name is changed to %s\n",encInfo->stego_image_fname);
    }
    else
    {
        printf("Provide .bmp file\n");
        return e_failure;
    }

    return e_success;
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("Opening Source Image");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

    	return e_failure;
    }
    else
    {
        printf("Source Image file is opened Successfully 👍\n");
    }

    //Secret File
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    //For Error handling
    if(encInfo->fptr_secret == NULL)
    {
        perror("Opening Secret File");
        fprintf(stderr, "Error : Unaable to open this %s file\n",encInfo->secret_fname);

        return e_failure;
    }
    else
    {
        printf("Secret.txt file is opened Successfully 👍\n");
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("Opening Stego Image");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

    	return e_failure;
    }
    else
    {
        printf("Stego Image file is opened Successfully 👍\n");
    }
    
    // No failure return e_success
    return e_success;
}

uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return the pointer to the starting of the file & Return image capacity
    rewind(fptr_image);
    return width * height * 3;
}

Status check_capacity(EncodeInfo *encInfo)
{
    printf("Enter the Magic String\n");
    scanf(" %19[^\n]", encInfo->magic);

    if(strlen(encInfo->magic) > 20)
    {
        printf("Magic String is too long Please provide the Magic String of length less than 20\n");
        return e_failure;
    }
    
    // MOVE the secret_fptr to the last
    fseek(encInfo->fptr_secret,0,SEEK_END);
    encInfo->size_secret_file = ftell(encInfo->fptr_secret);
    long size_of_info = sizeof(int) + strlen(encInfo->magic) + sizeof(int) + strlen(encInfo->extn_secret_file) + sizeof(int) + encInfo->size_secret_file;
    
    //strlen(encInfo->magic) * 8 + sizeof(int) * 8 + strlen(encInfo->extn_secret_file) * 8 + sizeof(int) * 8 + ftell(encInfo->fptr_secret) * 8 

    rewind(encInfo->fptr_secret);

    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);

    printf("Checking for %s capacity to handle %s ...............\n",encInfo->src_image_fname, encInfo->secret_fname);
    if((long)encInfo->image_capacity > size_of_info * 8)
        return e_success;

    return e_failure;
}

Status do_encoding(EncodeInfo *encInfo)
{
    if (open_files(encInfo) == e_failure)
    {
        printf("Error to open the files\n");
        return e_failure;
    }
    printf("All Files are opened Successfully 👍 \n");

    if(check_capacity(encInfo) == e_failure)
    {
        printf("Capacity is not sufficient to encode the data and Magic String\n");
        return e_failure;
    }
    printf("Capacity is sufficient to encode the Data and Magic String\n");

    if(copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
    {
        printf("Header is Not Copied Successfully to the Stego Image\n");
        return e_failure;
    }
    printf("Header is Copied Successfully to the Stego Image\n");

    if(encode_size_of_MS(encInfo) == e_failure)
    {
        printf("Failed to encode secret file size\n");
        return e_failure;
    }

    if(encode_magic_string(encInfo->magic, encInfo) == e_failure)
    {
        printf("Failed to Encode Magic String to the stego image\n");
        return e_failure;
    }
    printf("Magic String Encoded Successfully\n");

    if(encode_secret_file_extn_size(encInfo) == e_failure)
    {
        printf("Failed to Encode Secret File Extension size\n");
        return e_failure;
    }

    if(encode_secret_file_extn(encInfo->extn_secret_file,encInfo) == e_failure)
    {
        printf("Failed to Encode Secret File Extension to the stego image\n");
    }

    if(encode_secret_file_size(encInfo) == e_failure)
    {
        printf("Failed to Encode Secret File Size to the stego image\n");
        return e_failure;
    }

    if(encode_secret_file_data(encInfo) == e_failure)
    {
        printf("Failed to Encode the secret data to the stego image\n");
        return e_failure;
    }
    printf("Successfully Encoded the secret data to the stego image\n");

    if(copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
    {
        printf("Failed to copy rem data to the stego image\n");
        return e_failure;
    }
    printf("Successfully Copied the rem data to the stego image\n");

    fclose_files(encInfo);

    return e_success;
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char str[54];

    if(fread(str, 1, 54, fptr_src_image) != 54)
    {
        fprintf(stderr, "Error: Unable to read the header information from the source image file\n");
        return e_failure;
    }
    printf("Header is read successfully from the source image file\n");

    if(fwrite(str, 1, 54, fptr_dest_image) != 54)
    {
        fprintf(stderr, "Error: Unable to write the header information to the destination image file\n");
        return e_failure;
    }
    printf("Header is written successfully to the destination image file\n");

    return e_success;
}

Status encode_size_of_MS(EncodeInfo *encInfo)
{
    int size_MS = strlen(encInfo->magic);
    char arr[32];

    if(fread(arr, 1, 32, encInfo->fptr_src_image) != 32)
    {
        printf("Error in Reading 32 bytes from the source image file\n");
        return e_failure;
    }

    encode_int_image(arr,size_MS);

    if(fwrite(arr, 1, 32, encInfo->fptr_stego_image) != 32)
    {
        printf("Error in Writing 32 bytes to the stego image file\n");
        return e_failure;
    }

    return e_success;
}

void encode_int_image(char *arr,int data)
{
    for(int i = 0; i < 32; i++)
    {
        arr[i] = (arr[i] & ~1);             //For Clearing the LSB bit
        int get_bit = (data >> i) & 1;      //For getting the 'i'th bit
        arr[i] = arr[i] | get_bit;
    }
}

Status encode_magic_string(char *magic, EncodeInfo *encInfo)
{
    encode_string_to_image(magic,strlen(magic),encInfo->fptr_src_image,encInfo->fptr_stego_image);
    return e_success;
}

void encode_string_to_image(char *str,int size,FILE *fptr_src_image,FILE *fptr_stego_image)
{
    for(int i = 0; i < size; i++)
    {
        char arr[8];
        if(fread(arr, 1, 8, fptr_src_image) != 8)
        {
            printf("Error in Reading 8 bytes from the source image file\n");
            return;
        }

        encode_char_to_image(arr,str[i]);

        if(fwrite(arr, 1, 8, fptr_stego_image) != 8)
        {
            printf("Error in Writing 8 bytes to the stego image file\n");
            return;
        }
    }
}

void encode_char_to_image(char *arr,char data)
{
    for(int i = 0; i < 8; i++)
    {
        arr[i] = (arr[i] & ~1);           // For clearing the LSB bit
        int get_bit = (data >> i) & 1;    // For getting the 'i'th bit
        arr[i] = arr[i] | get_bit;
    }
}

Status encode_secret_file_extn_size(EncodeInfo *encInfo)
{
    int size_EXT = strlen(encInfo->extn_secret_file);
    char arr[32];

    if(fread(arr, 1, 32, encInfo->fptr_src_image) != 32)
    {
        printf("Error in Reading 32 bytes from the source image file\n");
        return e_failure;
    }

    encode_int_image(arr,size_EXT);

    if(fwrite(arr, 1, 32, encInfo->fptr_stego_image) != 32)
    {
        printf("Error in Writing 32 bytes to the stego image file\n");
        return e_failure;
    }

    return e_success;
}

Status encode_secret_file_extn(char *file_extn,EncodeInfo *encInfo)
{
    encode_string_to_image(file_extn,strlen(file_extn),encInfo->fptr_src_image,encInfo->fptr_stego_image);
    return e_success;
}

Status encode_secret_file_size(EncodeInfo *encInfo)
{
    char arr[32];

    if(fread(arr, 1, 32, encInfo->fptr_src_image) != 32)
    {
        printf("Error in Reading 32 bytes from the source image file\n");
        return e_failure;
    }

    encode_int_image(arr,encInfo->size_secret_file);

    if(fwrite(arr, 1, 32, encInfo->fptr_stego_image) != 32)
    {
        printf("Error in Writing 32 bytes to the stego image file\n");
        return e_failure;
    }

    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    rewind(encInfo->fptr_secret);
    for(long i = 0; i < encInfo->size_secret_file; i++)
    {
        char ch;
        if(fread(&ch, 1, 1, encInfo->fptr_secret) != 1)
        {
            printf("Error in reading secret file data\n");
            return e_failure;
        }
        encode_string_to_image(&ch, 1, encInfo->fptr_src_image, encInfo->fptr_stego_image);
    }
    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;
    while(fread(&ch, 1, 1, fptr_src) == 1)
    {
        if(fwrite(&ch, 1, 1, fptr_dest) != 1)
        {
            printf("Error in writing the remaining image data to the stego image file 👎\n");
            return e_failure;
        }
    }

    printf("Remaining image data copied successfully to the stego image file 👍\n");
    return e_success;
}

void fclose_files(EncodeInfo *encInfo)
{
    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);
}
