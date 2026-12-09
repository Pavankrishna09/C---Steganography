#include<stdio.h>
#include"decode.h"
#include<string.h>

Status do_decoding(char *argv[], DecodeInfo *decInfo)
{
    if(validate_decode_args(argv,decInfo)==failure)
        return failure;

    if(open_img_file(decInfo)==failure)
        return failure;

    if(skip_bmp_header(decInfo)==failure)
        return failure;
        
    if(decode_magic_string(decInfo)==failure)
        return failure;
   
    if(decode_secret_file_extn(decInfo)==failure)
        return failure;

    strcat(decInfo->output_secret_fname, decInfo->extnsion);
    printf("%s\n",decInfo->output_secret_fname);

    if(open_output_file(decInfo)==failure)
    {
        return failure;
    }

    if(decode_secret_file_data(decInfo)==failure)
    {
        return failure;
    }

    fclose(decInfo->stego_img);
    fclose(decInfo->output_secret_fptr);
    return success;
}

Status open_img_file(DecodeInfo *decInfo)
{
    decInfo->stego_img=fopen(decInfo->stego_name,"rb");

    if(decInfo->stego_img==NULL)
    {
        perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open the source file %s\n", decInfo->stego_name);

    	return failure;
    }
    return success;
}

Status skip_bmp_header(DecodeInfo* decInfo)
{
    if(fseek(decInfo->stego_img,54,SEEK_SET)!=0)
    {
        return failure;
    }
    return success;
}

Status decode_1byte_from_lsb(char *buffer,char *data)
{
    unsigned char ch = 0;
    for (int i = 0; i < 8; i++)
        ch = (ch << 1) | (buffer[i] & 1);
    *data = (char)ch;
    return success;
}

Status decode_4byte_from_lsb(char *buffer_32,int *data)
{
    unsigned int value = 0;

    for(int i=0;i<32;i++)
    {
        value=(value<<1)|(buffer_32[i]&1);
    }

    *data = (int)value;
    return success;
}
Status decode_magic_string(DecodeInfo *decInfo)
{
    char buffer[8];
    char decoded_char;
    //char magic_string[strlen(MAGIC_STRING)+1];
    size_t len = strlen(MAGIC_STRING);
    char magic_string[len + 1];

    for (size_t i = 0; i < len; i++)
    {
        if (fread(buffer, 1, 8, decInfo->stego_img) != 8)
            return failure;
        if (decode_1byte_from_lsb(buffer, &decoded_char) == failure)
            return failure;
        magic_string[i] = decoded_char;
    }
    magic_string[len] = '\0';

    if (strcmp(magic_string, MAGIC_STRING) != 0)
    {
        fprintf(stderr, "ERROR: Magic string mismatch\n");
        return failure;
    }
    return success;
}
Status validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    int n=strlen(argv[2]);
    if((strcmp(argv[2]+n-4,".bmp")==0))
    {
        strcpy(decInfo->stego_name,argv[2]);

        printf("%s\n",decInfo->stego_name);
    }
    else
    {
        printf("Error: file must contains .bmp\n");
        printf("./a.out -d <.bmp> <output_secret_file>\n");
        return failure;
    }

    if(argv[3]==NULL)
    {
        strcpy(decInfo->output_secret_fname,"output_secret");
        //printf("%s\n",decInfo->output_secret_fname);
    }
    else
    {
        char *y=strrchr(argv[3],'.');
        if(y!=NULL)
        {
            size_t len=y-argv[3];
            strncpy(decInfo->output_secret_fname,argv[3],len);
            decInfo->output_secret_fname[len]='\0';
            //printf("%s\n",decInfo->output_secret_fname);
        }
        else
        {
            strcpy(decInfo->output_secret_fname,argv[3]);
        }
    }
    return success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    char buffer_32[32];
    char buffer[8];
    char decoded_char;

    if(fread(buffer_32,1,32,decInfo->stego_img)!=32)
    {
        return failure;
    }

    if(decode_4byte_from_lsb(buffer_32,&decInfo->extn_size)==failure)
    {
        return failure;
    }
    if(decInfo->extn_size>=sizeof(decInfo->extnsion))
    {
        return failure;
    }

    for(size_t i=0; i<decInfo->extn_size;i++)
    {
        if (fread(buffer,1,8,decInfo->stego_img)!= 8)
            return failure;
        if (decode_1byte_from_lsb(buffer,&decoded_char)==failure)
            return failure;
        
        decInfo->extnsion[i]=decoded_char;
    }
    decInfo->extnsion[decInfo->extn_size]='\0';
    //printf("%s\n",extension);

    return success;
}

Status open_output_file(DecodeInfo *decInfo)
{
    decInfo->output_secret_fptr =fopen(decInfo->output_secret_fname, "wb");

    if (decInfo->output_secret_fptr == NULL)
    {
        perror("fopen");
        return failure;
    }

    return success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char buffer_32[32];
    char buffer[8];
    char decoded_char;

    // Decode secret file size
    if(fread(buffer_32,1,32,decInfo->stego_img) != 32)
        return failure;

    if(decode_4byte_from_lsb(buffer_32,&decInfo->secret_file_size)==failure)
        return failure;

    //printf("Decoded size: %d\n", decInfo->secret_file_size);

if (decInfo->secret_file_size < 0)
    return failure;


    // Decoding secret file content
    for(int i=0;i<decInfo->secret_file_size;i++)
    {
        if(fread(buffer,1,8,decInfo->stego_img)!=8)
            return failure;

        if(decode_1byte_from_lsb(buffer,&decoded_char)==failure)
            return failure;

        //printf("%c",decoded_char);

        if(fwrite(&decoded_char,1,1,decInfo->output_secret_fptr)!=1)
            return failure;
    }

    return success;
}

