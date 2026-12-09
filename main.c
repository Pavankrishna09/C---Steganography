#include <stdio.h>
#include "encode.h"
#include "decode.h"

int main(int argc, char *argv[])
{
    EncodeInfo encodeInfo;
    DecodeInfo decodeInfo;

    if( argc == 1 )
    {
        printf("Error: No operation specified\n");
        printf("Usage: ./a.out <operation> <source.bmp> <secret file> <output.bmp>\n");
        //printf("Decoding: "-d", <source.bmp> <secret file> <output.bmp>");
        return 1;
	    // print -> Error + usage msg
    }

    int opr = check_operation(argv[1]);

    if( opr == encode )
    {
	if( argc < 4 || argc > 5 )
	{
        printf("Error: Arguments must be greater than or equal to 4 and less than equal to 5\n");
	    // print -> Error + usage msg
	    return 1;
	}
    else
    {
        if(do_encoding(argv,&encodeInfo)==success)
            printf("Encodng completed successfully\n");
        else
            printf("Encoding failed\n");
            return 1;
    }

    }
    else if( opr == decode )
    {
	    if( argc < 3 || argc > 4 )	
	    {
	        // print -> Error + usage msg
            printf("Error: Arguments must be greater than or equal to 4 and less than equal to 5\n");
	        return 0;
	    }
        else
        {
            if(do_decoding(argv,&decodeInfo)==success)
                printf("Decoding completed successfully\n");
            else
                printf("Decoding failed\n");
                return 1;

        }
    }
    else
    {
        printf("Unsupported file\n");
    }
    return 0;
}
