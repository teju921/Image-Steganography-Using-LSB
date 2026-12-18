#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "types.h"
#include "common.h"
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    // Step 1: Check stego image extension
    char *ptr = strstr(argv[2], ".bmp");

    if (ptr == NULL)
    {
        printf("Stego file is not a bmp file\n");
        return e_failure;
    }
    else
    {
        decInfo->stego_fname = argv[2];
    }

    // Step 2: Store output filename
    if (argv[3] != NULL)
    {
        strcpy(decInfo->output_fname, argv[3]);
    }
    else
    {
        strcpy(decInfo->output_fname, "decoded");
    }

    return e_success;
}
Status skip_bmp_header(FILE *fptr_stego_image)
{
    fseek(fptr_stego_image, 54, SEEK_SET);

    return e_success;
}
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    char image_buffer[8];
    char data;

    for (int i = 0; magic_string[i] != '\0'; i++)
    {
        fread(image_buffer, 8, 1, decInfo->fptr_stego_image);

        decode_lsb_to_byte(&data, image_buffer);

        if (data != magic_string[i])
        {
            return e_failure;
        }
    }

    return e_success;
}
Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char image_buffer[32];

    fread(image_buffer, 32, 1, decInfo->fptr_stego_image);

    decode_lsb_to_size(&decInfo->extn_size, image_buffer);

    return e_success;
}
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    char image_buffer[8];

    for (int i = 0; i < decInfo->extn_size; i++)
    {
        fread(image_buffer, 8, 1, decInfo->fptr_stego_image);

        decode_lsb_to_byte(&decInfo->extn_secret_file[i], image_buffer);
    }

    decInfo->extn_secret_file[decInfo->extn_size] = '\0';

    return e_success;
}
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    char image_buffer[32];

    fread(image_buffer, 32, 1, decInfo->fptr_stego_image);

    decode_lsb_to_size(&decInfo->output_file_size, image_buffer);

    return e_success;
}
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char image_buffer[8];
    char data;

    for (int i = 0; i < decInfo->output_file_size; i++)
    {
        fread(image_buffer, 8, 1, decInfo->fptr_stego_image);

        decode_lsb_to_byte(&data, image_buffer);

        fwrite(&data, 1, 1, decInfo->fptr_output);
    }

    return e_success;
}
Status decode_lsb_to_byte(char *data, char *image_buffer)
{
    *data = 0;

    for (int i = 0; i < 8; i++)
    {
        *data = (*data << 1) | (image_buffer[i] & 1);
    }

    return e_success;
}
Status decode_lsb_to_size(int *size, char *imageBuffer)
{
    *size = 0;

    for (int i = 0; i < 32; i++)
    {
        *size = (*size << 1) | (imageBuffer[i] & 1);
    }

    return e_success;
}
Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_fname, "rb");

    if (decInfo->fptr_stego_image == NULL)
    {
        return e_failure;
    }

    return e_success;
}
Status do_decoding(DecodeInfo *decInfo)
{
    // Step 1: Open stego image
    if (open_decode_files(decInfo) == e_failure)
    {
        printf("ERROR: Unable to open stego image\n");
        return e_failure;
    }

    // Step 2: Skip BMP header
    skip_bmp_header(decInfo->fptr_stego_image);

    // Step 3: Decode and validate magic string
    if (decode_magic_string(MAGIC_STRING, decInfo) == e_failure)
    {
        printf("ERROR: Magic string not found\n");
        return e_failure;
    }

    // Step 4: Decode extension size
    decode_secret_file_extn_size(decInfo);

    // Step 5: Decode secret file extension
    decode_secret_file_extn(decInfo);

    // Step 6: Add extension to output filename
    strcat(decInfo->output_fname, decInfo->extn_secret_file);

    // Step 7: Open output file
    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");

    if (decInfo->fptr_output == NULL)
    {
        printf("ERROR: Unable to create output file\n");
        return e_failure;
    }

    // Step 8: Decode secret file size
    decode_secret_file_size(decInfo);

    // Step 9: Decode secret file data
    decode_secret_file_data(decInfo);

    fclose(decInfo->fptr_stego_image);
    fclose(decInfo->fptr_output);

    return e_success;
}