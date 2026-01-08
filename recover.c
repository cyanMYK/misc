#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// Notes for consideration
// It felt like an obvious win to use recursion on the algorithm for this, although looking back at
// it now I'm starting to think that this is not the most efficient use of memory. Done in this way,
// the program will have a seperate buffer open for every image it finds before closing any of the
// files (which could lead to the system running out of memory for large data sets). I don't want to
// go back and rewrite it now as this is my first code to implement a recursive function (and I'm
// proud that it works!), but if I were to do this in production I'd use a safer method that closes
// each image file properly before moving on to the next one.

typedef uint8_t byte;

int checkSignature(byte *data);
int extractJPG(byte *block, FILE *data, int n);

int main(int argc, char *argv[])
{
    // Check for invalid usage
    if (argc != 2)
    {
        printf("Usage: recover [data.file]\n");
        return 1;
    }

    // open the raw data of the memory card from argv[1]
    FILE *data = fopen(argv[1], "r");
    if (data == NULL)
    {
        printf("Error opening data file\n");
        return 1;
    }

    // allocate memory buffer to store data for each block from the FAT card
    byte *block = malloc(512 * sizeof(byte));
    // begin extraction
    extractJPG(block, data, 0);

    // clean up memory
    free(block);
    fclose(data);
    return 0;
}

int extractJPG(byte *block, FILE *data, int n)
{
    // read 512 bytes from data in the 'block' buffer
    while (fread(block, 512, 1, data))
    {
        // when you find a jpg header, start writing into a file - else traverse to next block
        if (checkSignature(block))
        {
            // initialise new jpg file
            FILE *image;
            char filename[8];
            sprintf(filename, "%03i.jpg", n);
            image = fopen(filename, "w");
            if (image == NULL)
            {
                printf("Could not create image:%s\n", filename);
                return 2;
            }

            // write data into newly made file
            fwrite(block, 512, 1, image);
            
            // continue checking blocks of data
            while (fread(block, 512, 1, data))
            {
                if (!checkSignature(block))
                {
                    // add data to file if no new jpg header is detected
                    fwrite(block, 512, 1, image);
                }
                else
                {
                    // seek back 1 block and extract new jpg
                    fseek(data, -512, SEEK_CUR);
                    extractJPG(block, data, n + 1);
                    break;
                }
            }
            // close image file to save it once search is complete
            fclose(image);
        }
    }
    return 0;
}

int checkSignature(byte *data)
{
    if (data[0] == 0xff && data[1] == 0xd8 && data[2] == 0xff && (data[3] & 0xf0) == 0xe0)
    {
        return 1;
    }
    return 0;
}
