#ifndef DECODE_H
#define DECODE_H
#include "common.h"
typedef struct DecodeInfo
{
    char stego_name[30];
    FILE *stego_img;
    char output_secret_fname[100];
    FILE *output_secret_fptr;
    int extn_size;
    char extnsion[10];
    int secret_file_size;

}DecodeInfo;

/*validating command arguments*/
Status validate_decode_args(char *argv[], DecodeInfo *decInfo);

/*decode*/
Status do_decoding(char *argv[], DecodeInfo *decInfo);

/*opening image files*/
Status open_img_file(DecodeInfo *decInfo);

/*skip bmp header*/
Status skip_bmp_header(DecodeInfo* decInfo);

/*decode magic string*/
Status decode_magic_string(DecodeInfo* decInfo);

Status decode_1byte_from_lsb(char *buffer,char*data);

Status decode_4byte_from_lsb(char *buffer_32,int *data);

Status decode_secret_file_extn(DecodeInfo *decInfo);

Status open_output_file(DecodeInfo* decInfo);

Status decode_secret_file_data(DecodeInfo *decInfo);

#endif