#include <stdio.h>
#include "encode.h"
//#include "types.h"
#include <string.h>

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
Opr_type check_operation(char *option)
{
    if(strcmp(option,"-e")==0)
        return encode;
    else if(strcmp(option,"-d")==0)
        return decode;
    else
        return unsupported;
}

/* Read and validate Encode args from argv */
Status validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    int n=strlen(argv[2]);
    if(n>4)
    {
        if(strcmp(argv[2]+n-4,".bmp")==0)//points to source image file and checks the .bmp is 
                                         //exist are not from the n-4 postion...
        {
            encInfo->src_image_fname=argv[2];//stores in the src_image_file in the structure

            //printf("%s\n",encInfo->src_image_fname);
            printf("source file is .bmp format\nsource image is validated successfully\n");
        }
        else
        {
            printf("Error: soruce image file is not a .bmp\n");
            printf("usage: Read and validation is not successfully done\n");
            return failure;
        }

        if(strlen(argv[3])>2)
        {
            char *x=strrchr(argv[3],'.'); //checks and return the address from the '.' 
            if(x!=NULL)
            {
                encInfo->secret_fname=argv[3]; //store in the secret_fname in the sturcture
                strcpy(encInfo->secret_extn,x); //copy the x (from'.') into secret_extn
                encInfo->secret_extn_size=strlen(x); //stores the length of extension ex: .c,.txt
                //printf("%s\n",encInfo->secret_fname);
                printf("Secret file is validated successfully\n");
            }
            else
            {
                printf("Error: secret file must be with extensions of .c or .txt\n");
                return failure;
            }
        }
        else
        {
            printf("secret File must be saved with atleast one character\n");
            return failure;
        }

        if(argv[4]==NULL)
        {    
            encInfo->output_image_fname="stego.bmp";
            //printf("%s\n",encInfo->output_image_fname);
            printf("Output file is created successfully\n");
        }
        else
        {
            if(strlen(argv[4])>4)
            {
                int n=strlen(argv[4]);
                if(strcmp(argv[4]+n-4,".bmp")==0)
                {
                    encInfo->output_image_fname=argv[4];
                    printf("Output file is validated successfully\n");
                    //printf("%s\n",encInfo->output_image_fname);
                }
                else
                {
                    printf("Error: output file is not a .bmp\n");
                    printf("usage: Read and validation is not successfully done\n");
                    return failure;
                }
            }
            else
            {
                printf("OutputFile: must be saved with atleast one character\n");
                return failure;
            }
        }
    }
    else
    {
        printf("source File must be saved with atleast one character\n");
        return failure;
    }
    return success;
}

/* Perform the encoding */
Status do_encoding(char *argv[], EncodeInfo *encInfo)
{
    if(validate_encode_args(argv,encInfo)==failure)
    {
        return failure;
    }
    if(open_files(encInfo)==failure)
    {
        return failure;
    }
    if(check_capacity(encInfo)==failure)
    {
         return failure;
    }
    if(copy_bmp_header(encInfo)==failure)
    {
        return failure;
    }
    if(encode_magic_string(MAGIC_STRING,encInfo)==failure)
    {
        return failure;
    }
    if(encode_secret_file_extn(encInfo)==failure)
    {
        return failure;
    }
    if(encode_secret_file_data(encInfo)==failure)
    {
        return failure;
    }

    if(copy_remaining_img_data(encInfo)==failure)
    {
        return failure;
    }
    return success;
}

unsigned int get_image_size_for_bmp(FILE *fptr_image)
{
    unsigned int width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

//get secret file size
unsigned int get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);
    long size = ftell(fptr);
    rewind(fptr);
    return (unsigned int)size;
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: success or failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    encInfo->src_image_fptr = fopen(encInfo->src_image_fname, "rb");

    if (encInfo->src_image_fptr == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open the source file %s\n", encInfo->src_image_fname);

    	return failure;
    }

    encInfo->secret_fptr = fopen(encInfo->secret_fname, "rb");

    if (encInfo->secret_fptr == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open the secret file %s\n", encInfo->secret_fname);

    	return failure;
    }

    encInfo->output_image_fptr = fopen(encInfo->output_image_fname, "wb");

    if (encInfo->output_image_fptr == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open the output file %s\n", encInfo->output_image_fname);

        fclose(encInfo->src_image_fptr);
        fclose(encInfo->secret_fptr);

        encInfo->src_image_fptr = NULL;
        encInfo->secret_fptr = NULL;
    	return failure;
    }
    return success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    //image file size 
    encInfo->src_image_file_size=get_image_size_for_bmp(encInfo->src_image_fptr);
    //printf("%ld\n",encInfo->src_image_file_size);

    //secret file size 
    encInfo->secret_file_size=get_file_size(encInfo->secret_fptr);
    //printf("%ld\n",encInfo->secret_file_size);

    //Metadata
    unsigned int required_bytes=((strlen(MAGIC_STRING)+ sizeof(int)+ strlen(encInfo->secret_extn)
                            + sizeof(int)+encInfo->secret_file_size)*8);
    //printf("%d\n",required_bytes);


    if(encInfo->src_image_file_size > required_bytes)
    {
        return success;
    }
    else
    {
        printf("Erorr: Image file size is insufficient\n");
        return failure;
    }
}

Status copy_bmp_header(EncodeInfo *encInfo)
{
    char buffer[54];

    rewind(encInfo->src_image_fptr);

    //copying the header data from soruce image in to array
    if(fread(buffer,1,54,encInfo->src_image_fptr)!=54)
    {
        return failure;
    }

    //writing the header data of source image to output image
    if(fwrite(buffer,1,54,encInfo->output_image_fptr)!=54)
    {
        return failure;
    }
    return success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char img_bytes[8];

    for (int i = 0; magic_string[i] != '\0'; i++)
    {
        if (fread(img_bytes,1,8,encInfo->src_image_fptr) != 8)
        {
            return failure;
        }
        if (encode_1byte_to_lsb(magic_string[i],img_bytes) == failure)
        {
            return failure;
        }
        if (fwrite(img_bytes,1,8, encInfo->output_image_fptr) != 8)
        {
            return failure;
        }
    }
    return success;
}

Status encode_1byte_to_lsb(char data, char *buffer_8)
{
    for (int i=0;i<8;i++)
    {
        int bit = (data>>(7-i)) & 1;

        buffer_8[i] = (buffer_8[i]&0xFE) | bit;
    }
    return success;
}

Status encode_4byte_to_lsb(int data, char *buffer_32)
{
    for (int i=0;i<32;i++)
    {
        int bit = (data>>(31-i)) & 1;

        buffer_32[i] = (buffer_32[i]&0xFE) | bit;
    }
    return success;
}

Status encode_secret_file_extn(EncodeInfo *encInfo)
{
    char img_buffer[32];
    //Encode the exten size(.txt)
    //read 32 bytes from the source image fptr
    if(fread(img_buffer,1,32,encInfo->src_image_fptr)!=32)
    {
        return failure;
    }

    //encode 4bytes to lsb
    if(encode_4byte_to_lsb(encInfo->secret_extn_size,img_buffer)==failure)
    {
        return failure;
    }

    //write 32 bytes to the output file
    if(fwrite(img_buffer,1,32,encInfo->output_image_fptr)!=32)
    {
        return failure;
    }

    //encode the extn
    char bytes[8];

    for(int i=0;encInfo->secret_extn[i]!='\0';i++)
    {
        if(fread(bytes,1,8,encInfo->src_image_fptr)!=8)
        {
            return failure;
        }

        if(encode_1byte_to_lsb(encInfo->secret_extn[i],bytes)==failure)
        {
            return failure;
        }

        fwrite(bytes,1,8,encInfo->output_image_fptr);
    }
    return success;
}


Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char secret_bytes[8];
    char data;

    if(encode_secret_file_size(encInfo->secret_file_size,encInfo)==failure)
    {
        return failure;
    }

    for(int i=0;i<encInfo->secret_file_size;i++)
    {

        if(fread(&data,1,1,encInfo->secret_fptr)!=1)
        {
            return failure;
        }
        if(fread(secret_bytes,1,8,encInfo->src_image_fptr)!=8)
        {
            return failure;
        }

        encode_1byte_to_lsb(data,secret_bytes);

        if(fwrite(secret_bytes,1,8,encInfo->output_image_fptr)!=8)
        {
            return failure;
        }
    }
    return success;

}

Status encode_secret_file_size(long size, EncodeInfo *encInfo)
{
    char img_buffer[32];

    if(fread(img_buffer,1,32,encInfo->src_image_fptr)!=32)
    {
        return failure;
    }

    encode_4byte_to_lsb(size,img_buffer);

    if(fwrite(img_buffer,1,32,encInfo->output_image_fptr)!=32)
    {
        return failure;
    }
    return success;
}


Status copy_remaining_img_data(EncodeInfo *encInfo)
{
    char ch;

    while (fread(&ch, 1, 1, encInfo->src_image_fptr) == 1)
    {
        if (fwrite(&ch, 1, 1, encInfo->output_image_fptr) != 1)
        {
            return failure;
        }
    }

    return success;
}

