#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
#include <string.h>

OperationType check_operation_type(char *);

int main(int argc, char *argv[])
{
    /* Step 1: Check whether enough command-line arguments are given */
    //printf("Argument count = %d\n", argc);
    if (argc < 3)
    {
        printf("ERROR: Insufficient arguments\n");
        printf("Usage for encoding: ./a.out -e <source_image> <secret_file> [output_image]\n");
        printf("Usage for decoding: ./a.out -d <stego_image> [output_file]\n");
        return 1;
    }

    /* Step 2: Check the operation type */
    OperationType operation = check_operation_type(argv[1]);

    if (operation == e_encode)
    {
        EncodeInfo encInfo;

        /* Step 3: Validate encoding arguments */
        if (read_and_validate_encode_args(argv, &encInfo) == e_failure)
        {
            printf("ERROR: Invalid encoding arguments\n");
            return 1;
        }

        printf("Encoding arguments are valid.\n");

        /* Step 4: Perform encoding */
        if (do_encoding(&encInfo) == e_failure)
        {
            printf("ERROR: Encoding failed\n");
            return 1;
        }

        printf("Encoding completed successfully.\n");
    }
    else if (operation == e_decode)
    {
        printf("Decoding operation selected.\n");

        /*
         * Decoding code will be added later.
         */
        DecodeInfo decInfo;

        if (read_and_validate_decode_args(argv, &decInfo) == e_failure)
        {
            printf("ERROR: Validation Failed\n");
            return e_failure;
        }
        printf("Validation Successful\n");

        if (do_decoding(&decInfo) == e_failure)
        {
            printf("ERROR: Decoding Failed\n");
            return e_failure;
        }

        printf("Decoding Successful\n");
    }
    else
    {
        /* Step 5: Invalid operation */
        printf("ERROR: Unsupported operation '%s'\n", argv[1]);
        printf("Use -e for encoding or -d for decoding.\n");
        return 1;
    }

    return 0;
}

OperationType check_operation_type(char *symbol)
{
    //step 1 -> check symbol is -e or not
        // yes -> return e_encode
    
     if (strcmp(symbol, "-e") == 0)
    {
        return e_encode;
    }

    // step 2 -> check symbol is -d or not
        // yes -> return e_decode
    else if (strcmp(symbol, "-d") == 0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
    
}