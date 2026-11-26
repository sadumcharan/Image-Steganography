#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

OperationType check_operation_type(char *argv[])
{
    if (strcmp(argv[1], "-e") == 0)
        return e_encode;
    else if (strcmp(argv[1], "-d") == 0)
        return e_decode;
    else
        return e_unsupported;
}

int main(int argc, char *argv[])
{
    if(argc < 2)
    {
        printf("ERROR: Operation type missing\n");
        printf("Usage for Encoding: ./a.out -e beautiful.bmp secret.txt stego.bmp\n");
        printf("Usage for Decoding: ./a.out -d stego.bmp output.txt\n");
        return e_failure;
    }

    OperationType res =  check_operation_type(argv);

    if(res == e_encode)
    {
        printf("You Choosed Encoding\n");
        if(argc < 4 || argc > 5)
        {
            printf("ERROR: Invalid number of arguments for encoding\n");
            printf("Usage: ./a.out -e beautiful.bmp secret.txt stego.bmp\n");
            return e_failure;
        }
        EncodeInfo encInfo;
        if(read_and_validate_encode_args(argv, &encInfo) == e_success)
        {
            printf("Read and Validate Successfull\n");
            if(do_encoding(&encInfo) == e_success)
            {
                printf("------------->   Encoding is Done Successfully👍   <---------------------\n");
                return e_success;
            }
            else
            {
                printf("--------------->  Encoding is not Done Successfully👎  <-------------------\n");
                return e_failure;
            }
        }
        else
        {
            printf("Read and Validate Unsuccessfull\n");
            exit(0);
        }
    }
    else if (res == e_decode)
    {
        printf("You Choosed Decoding\n");
        if(argc < 3 || argc > 4)
        {
            printf("ERROR: Invalid number of arguments for decoding\n");
            printf("Usage: ./a.out -d  stego.bmp output.txt\n");
            return e_failure;
        }
        DecodeInfo decInfo;
        if(read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            printf("Read and Validate Successfull\n");
            if(do_decoding(&decInfo) == e_success)
            {
                printf("------------->   Decoding is Done Successfully👍   <---------------------\n");
                return e_success;
            }
            else
            {
                printf("--------------->  Decoding is not Done Successfully👎  <-------------------\n");
                return e_failure;
            }
        }
        else
        {
            printf("Read and Validate Unsuccessfull\n");
            exit(0);
        }
    }
    else
    {
        printf("Invalid Input\n");
        printf("Suggestion for Encoding is ./a.out -e beautiful.bmp secret.txt stego.bmp\n");
        printf("Suggestion for Decoding is ./a.out -d stego.bmp output.txt\n");
        exit(0);
    }

    return e_success;
}
