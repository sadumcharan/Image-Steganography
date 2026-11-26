#ifndef DECODE_H
#define DECODE_H

#include "types.h" // Contains user defined types

/* 
 * Structure to store information required for
 * decoding secret file from source Image
 * Info about output and intermediate data is
 * also stored
 */

#define MAX_SECRET_BUF_SIZE 1
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)
#define MAX_FILE_SUFFIX 5

typedef struct _DecodeInfo
{
    /*Magic String*/
    char magic[20];

    /*Stego Image info */
    char *src_image_fname;
    FILE *fptr_src_image;
    uint image_capacity;

    /* Secret File Info */
    char secret_fname[MAX_FILE_SUFFIX + 20];
    int output_file_provided;
    FILE *fptr_secret;
    char extn_secret_file[MAX_FILE_SUFFIX];
    long size_secret_file;

} DecodeInfo;

/*Decoding Function Prototype*/

/*Read and Validate decode args from argv*/
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/*Opening Files */
Status open_files_decode(DecodeInfo *decInfo);

/* Perform the decoding */
Status do_decoding(DecodeInfo *decInfo);

/* Skip the 54-byte BMP header of the stego image*/
Status skip_bmp_header(FILE *fptr_stego_image);

/*Read Expected Magic String from User*/
Status read_magic_string_from_user(DecodeInfo *decInfo);

/* Decoding Magic String */
Status decode_magic_string(char *magic, DecodeInfo *decInfo);

/*Decoding a single character from LSB of image*/
char decode_char_from_image(char *image_buffer);

/*Decode Secret File Extension Size */
Status decode_secret_file_extn_size(DecodeInfo *decInfo,int *size);

/*Decode an integer (4 bytes) from LSBs of 32 image bytes */
int decode_int_from_lsb(char *image_buffer);

/* Decode secret file extension itself */
Status decode_secret_file_extn(int size, DecodeInfo *decInfo);

/*Opening the secret file after decoding the extension*/
Status open_secret_file_decode(DecodeInfo *decInfo);

/*Decode secret file size */
Status decode_secret_file_size(DecodeInfo *decInfo);

/* Decode the actual secret file data and write it out */
Status decode_secret_file_data(DecodeInfo *decInfo);

/* Decode a string of given size from image */
Status decode_string_from_image(char *str, int size, FILE *fptr_stego_image);

/* Close all open files */
void fclose_files_decode(DecodeInfo *decInfo);

#endif
