#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "common.h"

uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;

    fseek(fptr_image, 18, SEEK_SET);

    fread(&width, sizeof(uint), 1, fptr_image);
    fread(&height, sizeof(uint), 1, fptr_image);

    return width * height * 3;
}
uint get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);

    uint size = ftell(fptr);

    rewind(fptr);

    return size;
}
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    // Step 1: Check source image extension
    char *ptr = strstr(argv[2], ".bmp");

    if (ptr == NULL)
    {
        printf("Source file is not a bmp file\n");
        return e_failure;
    }
    else
    {
        encInfo->src_image_fname = argv[2];
    }

    // Step 2: Check secret file extension
    char *ptr1 = strrchr(argv[3], '.');

    if (ptr1 == NULL)
    {
        printf("Secret file does not have an extension\n");
        return e_failure;
    }
    else
    {
        encInfo->secret_fname = argv[3];
    }

    // Step 3: Store secret file extension
    strcpy(encInfo->extn_secret_file, ptr1);

    // Step 4: Check output image filename
    if (argv[4] != NULL)
    {
        char *ptr2 = strstr(argv[4], ".bmp");

        if (ptr2 == NULL)
        {
            printf("Output file is not a bmp file\n");
            return e_failure;
        }
        else
        {
            encInfo->stego_image_fname = argv[4];
        }
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success;
}
Status open_files(EncodeInfo *encInfo)
{
    // Open source image
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");

    if (encInfo->fptr_src_image == NULL)
    {
        return e_failure;
    }

    // Open secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");

    if (encInfo->fptr_secret == NULL)
    {
        return e_failure;
    }

    // Open output image
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");

    if (encInfo->fptr_stego_image == NULL)
    {
        return e_failure;
    }

    return e_success;
}
Status check_capacity(EncodeInfo *encInfo)
{
    // Get the image capacity
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);

    // Get the secret file size
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    // Calculate the required bits
    uint required_size = (strlen(MAGIC_STRING) * 8)
                       + 32
                       + (strlen(encInfo->extn_secret_file) * 8)
                       + 32
                       + (encInfo->size_secret_file * 8);

    if (encInfo->image_capacity >= required_size)
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char header[54];

    rewind(fptr_src_image);

    fread(header, 54, 1, fptr_src_image);

    fwrite(header, 54, 1, fptr_dest_image);

    return e_success;
}
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    for (int i = 0; magic_string[i] != '\0'; i++)
    {
        char image_buffer[8];

        fread(image_buffer, 8, 1, encInfo->fptr_src_image);

        encode_byte_to_lsb(magic_string[i], image_buffer);

        fwrite(image_buffer, 8, 1, encInfo->fptr_stego_image);
    }

    return e_success;
}
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char image_buffer[32];

    fread(image_buffer, 32, 1, encInfo->fptr_src_image);

    encode_size_to_lsb(size, image_buffer);

    fwrite(image_buffer, 32, 1, encInfo->fptr_stego_image);

    return e_success;
}
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    for (int i = 0; file_extn[i] != '\0'; i++)
    {
        char image_buffer[8];

        fread(image_buffer, 8, 1, encInfo->fptr_src_image);

        encode_byte_to_lsb(file_extn[i], image_buffer);

        fwrite(image_buffer, 8, 1, encInfo->fptr_stego_image);
    }

    return e_success;
}
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char image_buffer[32];

    fread(image_buffer, 32, 1, encInfo->fptr_src_image);

    encode_size_to_lsb(file_size, image_buffer);

    fwrite(image_buffer, 32, 1, encInfo->fptr_stego_image);

    return e_success;
}
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    rewind(encInfo->fptr_secret);

    for (int i = 0; i < encInfo->size_secret_file; i++)
    {
        char ch;
        char image_buffer[8];

        fread(&ch, 1, 1, encInfo->fptr_secret);

        fread(image_buffer, 8, 1, encInfo->fptr_src_image);

        encode_byte_to_lsb(ch, image_buffer);

        fwrite(image_buffer, 8, 1, encInfo->fptr_stego_image);
    }

    return e_success;
}
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    for (int i = 0; i < 8; i++)
    {
        int bit = (data >> (7 - i)) & 1;

        image_buffer[i] = (image_buffer[i] & ~1) | bit;
    }

    return e_success;
}
Status encode_size_to_lsb(int size, char *imageBuffer)
{
    for (int i = 0; i < 32; i++)
    {
        int bit = (size >> (31 - i)) & 1;

        imageBuffer[i] = (imageBuffer[i] & ~1) | bit;
    }

    return e_success;
}
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    while (fread(&ch, 1, 1, fptr_src) > 0)
    {
        fwrite(&ch, 1, 1, fptr_dest);
    }

    return e_success;
}
Status do_encoding(EncodeInfo *encInfo)
{
    // Step 1: Open all files
    if (open_files(encInfo) == e_failure)
    {
        printf("ERROR: Unable to open files\n");
        return e_failure;
    }
    printf("Files opened successfully\n");

    // Step 2: Check image capacity
    if (check_capacity(encInfo) == e_failure)
    {
        printf("ERROR: Image capacity is insufficient\n");
        return e_failure;
    }
    printf("Image capacity is sufficient\n");

    // Step 3: Copy BMP header
    if (copy_bmp_header(encInfo->fptr_src_image,
                        encInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }

    // Step 4: Encode magic string
    if (encode_magic_string(MAGIC_STRING, encInfo) == e_failure)
    {
        return e_failure;
    }

    // Step 5: Encode extension size
    if (encode_secret_file_extn_size(strlen(encInfo->extn_secret_file),
                                     encInfo) == e_failure)
    {
        return e_failure;
    }

    // Step 6: Encode extension
    if (encode_secret_file_extn(encInfo->extn_secret_file,
                                encInfo) == e_failure)
    {
        return e_failure;
    }

    // Step 7: Encode secret file size
    if (encode_secret_file_size(encInfo->size_secret_file,
                                encInfo) == e_failure)
    {
        return e_failure;
    }

    // Step 8: Encode secret file data
    if (encode_secret_file_data(encInfo) == e_failure)
    {
        return e_failure;
    }

    // Step 9: Copy remaining image data
    if (copy_remaining_img_data(encInfo->fptr_src_image,
                                encInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }

    printf("Encoding completed successfully\n");

    return e_success;
}