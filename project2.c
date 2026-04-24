#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>

// Struct for an image, containing its dimensions and pixel data
// DO NOT CHANGE ANYTHING ABOUT THIS or the testers will break!
struct bitmap
{
	int width;
	int height;
	int *pixels;

	//added one new variable
	short color_depth;
};

const int DIB_HEADER_SIZE = 14;
const int BMP_HEADER_SIZE = 40;

// Make "byte" mean "unsigned char"
typedef unsigned char byte;

// Calculates the stride of a .bmp file.
// (The stride is how many bytes of memory a single row of
// the image requires.)
inline int bmp_file_stride(struct bitmap *bmp);

// Calculates the total size that a .bmp file for this bitmap
// would need (in bytes)
inline int bmp_file_size(struct bitmap *bmp);

// Opens the file with the given name and maps it into memory
// so that we can access its contents through pointers.
void *map_file_for_reading(char *filename);

// Opens (and creates if necessary) the file with the given name
// and maps it into memory so that we can access its contents
// through pointers. 
void *map_file_for_writing(char *filename, int file_size);

// Takes the contents of a bitmap file (bmp_file) and reads
// its data, filling in the struct bitmap pointed to by bmp.
// Returns 0 if everything worked, -1 if the file data isn't
// valid.
int read_bitmap(void *bmp_file, struct bitmap *bmp);

// Converts between a packed pixel (0xRRGGBB) and its components.
void rgb_to_pixel(int *p, int r, int g, int b);
void pixel_to_rgb(int p, int *r, int *g, int *b);

// Step 4 functions
void bitmap_to_grayscale(struct bitmap *bmp);
void bitmap_posterize(struct bitmap *bmp);

// Step 5 functions
void bitmap_squash(struct bitmap *bmp);
void bitmap_mirror(struct bitmap *bmp);

void do_main_menu();

int main()
{
    // Write any testing code you wish ---



    /* Uncomment this if you want to run the menu-based application
     * (this won't do anything useful until you have completed at
     * least Steps 1 through 3). */
     do_main_menu();

	return 0;
}

int bmp_file_stride(struct bitmap *bmp)
{
    return (24 * bmp->width + 31) / 32 * 4;
}

int bmp_file_size(struct bitmap *bmp)
{
    int stride = bmp_file_stride(bmp);
    return DIB_HEADER_SIZE
        + BMP_HEADER_SIZE
        + stride * bmp->height;
}

void *map_file_for_reading(char *filename)
{
    // A) Use open() to open the file for reading.

    int fd = open(filename, O_RDONLY);

    if(fd == -1) 
    {

        perror("open");
        return NULL;
    }

    
    // B) Use fstat() to determine the size of the file.

    struct stat statbuf;


    if(fstat(fd, &statbuf) == -1)
    {
        perror("fstat");
        close(fd); // Come back to this Drake!
        return NULL;
    
    } 

    off_t sizeOfFile = statbuf.st_size;

   

    // C) Call mmap() to map the file into memory.

    void *memoryOfFile = mmap(NULL, sizeOfFile, PROT_READ, MAP_SHARED, fd, 0);

    if(memoryOfFile == MAP_FAILED) 
    {
        perror("mmap");
        close(fd);
        return NULL;

    }

    // D) Close the file using close().

    close(fd);
    
    // E) Return the pointer returned from mmap().

    return memoryOfFile;

    // Default implementation: just returns NULL.
    //return NULL;
}

void *map_file_for_writing(char *filename, int file_size)
{
    // A) Use open() to open the file for writing.

    int fd = open(filename, O_RDWR | O_CREAT , 0644);

    if(fd == -1)
    {
        perror("open");
        return NULL;
    }
    
    
    // B) Use ftruncate() to set the size of the file.


    if(ftruncate(fd, file_size) == -1)
    {
        perror("ftruncate");
        close(fd);
        return NULL;
    }


    // C) Call mmap() to map the file into memory.


    void *memoryOfFile = mmap(NULL, file_size, PROT_WRITE, MAP_SHARED, fd, 0);

    if(memoryOfFile == MAP_FAILED)
    {

        perror("mmap");
        close(fd);
        return NULL;

    }

    // D) Close the file using close().

    close(fd);


    // E) Return the pointer returned from mmap().

    return memoryOfFile;


    // Default implementation: just returns NULL.
    //return NULL;

}

int read_bitmap(void *bmp_file, struct bitmap *bmp)
{
    // Cast bmp_file to a byte * so we can access it
    // byte by byte.
    byte *file = (byte *) bmp_file;

    // Check the magic: it should start with "BM"

        if(file[0] != 'B' || file[1] != 'M') 
        {
            printf("Not a BMP file");
            return -1;
        }

        //Pixel data offset for pixel data offset 
        int data_offset = *((int*)(file + 10));


        // Pixel data offset for width
        int width = *((int*)(file +18));

        //Pixel data offset for height

        int height = *((int*)(file + 22));

        // Pixel data offset for color_depth use short for 2 bytes

        short color_depth = *((short*)(file + 28));


        if(color_depth != 24)
        {

            printf("Color depth isn't 24 bits!");
            return -1;
        }

        // Pixel data offset for compression_method

        int compression_method = *((int*)(file + 30));

        if(compression_method != 0)
        {
            printf("The compression method does not equal 0!");
            return -1;

        }

        bmp->width = width;
        bmp->height = height;
        bmp->color_depth = color_depth;


       // Memory allocation for pixel data 
       bmp->pixels = (int*)malloc(width * height * sizeof(int));

       if (bmp->pixels == NULL) 
       {
        printf("Failed.\n");
        return -1;
       }
        


        // Compute the stride (number of bytes in one row)
        int stride = (24 * width + 31) / 32 * 4;

       //Nested for loops copied from project instructions
       
        for (int y = 0; y < height; ++y)
        {
        // Calculate where this row of pixels begins in the file
        // and assign it to the "row" variable
        // (Use the pixel data offset and stride)
        // Remember that the file stores rows from bottom to top!
        byte *row = file + data_offset + (height - 1 - y) * stride;

            for (int x = 0; x < width; ++x)
            {
            // Locate the B, G, and R bytes for the pixel (x, y)
            // (use the row variable - each pixel will be three bytes)

            int b = *(row++);

            int g = *(row++);

            int r = *(row++);
        
            // Assemble the R, G, B into a pixel value by using rgb_to_pixel()
           // Place the pixel (x, y) at the appropriate place in the pixels array.


            int i = y * width + x;

            rgb_to_pixel(&bmp->pixels[i], r, g, b);
        
        
            }
        }

    // Default implementation: just returns 0
        return 0;
}

void write_bitmap(void *bmp_file, struct bitmap *bmp)
{

    // Cast bmp_file to a byte * so we can access it
    // byte by byte.
    byte *file = (byte *) bmp_file;

    int stride = (24 * bmp->width + 31) / 32 * 4;

    // Fill in the rest :)

    file[0] = 'B';

    file[1] = 'M';
   
    // Pixel offset for file size 

    int file_size = bmp_file_size(bmp);

    *((int*)(file + 2)) = file_size;
    
    //Pixel offset for pixel data offset

    *((int*)(file + 10)) = 54;


    //Pixel data offset for header size

    *((int*)(file + 14)) = 40;


    //Pixel offset for width

    *((int*)(file + 18)) = bmp->width;

    // Pixel offset for height

    *((int*)(file + 22)) = bmp->height;

    // Pixel offset for color planes

    *((short*)(file + 26)) = 1;

    // Pixel offset for color depth

    *((short*)(file + 28)) = 24;

    // Pixel offset for compression method

    *((int*)(file + 30)) = 0;

    // Pixel offset for image size 

    int image_size = bmp->height * stride;

   *((int*)(file + 34)) = image_size;

    //Pixel offset for palette size 

    *((int*)(file + 46)) = 0;


    // Nested for loops copied from project instructions

    for (int y = 0; y < bmp->height; ++y)
    {
    // Calculate where this row of pixels begins in the file
    // and assign it to the "row" variable
    // (Use the pixel data offset and stride)
    // Remember that the file stores rows from bottom to top!
        byte *row = file + 54 + (bmp->height - y - 1) * stride;

        for (int x = 0; x < bmp->width; ++x)
        {
        // Get the pixel at (x, y) from bmp->pixels
        int pixel = bmp->pixels[y * bmp->width + x];

        // Decompose pixel into R, G, and B by using pixel_to_rgb()

        int r, g, b;

        pixel_to_rgb(pixel, &r, &g, &b);

        // Place the B, G, and R values into the appropriate location in
        // "row"

       row[3 * x] = b;
       row[3 * x + 1] = g;
       row[3 * x + 2] = r;

        }
    }

}

void rgb_to_pixel(int *p, int r, int g, int b)
{
    // Pack r, g, and b into an int value and save
    // into what p points to

    *p = ((unsigned int)r << 16) | ((unsigned int)g << 8) | (unsigned int)b;


}

void pixel_to_rgb(int p, int *r, int *g, int *b)
{
    // Separate the pixel p into its components
    // and save in the pointers

    *r = (p & 0xff0000) >> 16;

    *g = (p & 0x00ff00) >> 8;

    *b = p & 0xff;

}

// Step 4 functions
void bitmap_to_grayscale(struct bitmap *bmp)
{

    int r, g, b;
    int width = bmp->width;
    int height = bmp->height;

    for(int y =0; y < height; y++)
    {
        for(int x =0; x < width; x++)
        {

            int pixel = bmp->pixels[y * width + x];

            pixel_to_rgb(pixel, &r, &g, &b);

            int average = (r + g + b) / 3;

            int i = y * width + x;

            rgb_to_pixel(&bmp->pixels[i], average, average, average);

        }
    }
}

void bitmap_posterize(struct bitmap *bmp)
{

    int r, g, b;
    int width = bmp->width;
    int height = bmp->height;

    for(int y = 0; y < height; y++)
    {
        for(int x = 0; x < width; x++)
        {

            int pixel = bmp->pixels[y * width + x];

            pixel_to_rgb(pixel, &r, &g, &b);


            //Posterize red 

            if(r < 32)
            {
                r = 0;
            }
            else if (r < 96)
            {
                r = 64;
            }
            else if(r < 160)
            {
                r = 128;
            }
            else if(r < 224)
            {
                r = 192;
            }
            else
            {
                r = 255;
            }

           //Posterize green

            if(g < 32)
            {
                g = 0;
            }
            else if (g < 96)
            {
                g = 64;
            }
            else if(g < 160)
            {
                g = 128;
            }
            else if(g < 224)
            {
                g = 192;
            }
            else
            {
                g = 255;
            }

           
            //Posterize blue 

            if(b < 32)
            {
                b = 0;
            }
            else if (b < 96)
            {
                b = 64;
            }
            else if(b < 160)
            {
                b = 128;
            }
            else if(b < 224)
            {
                b = 192;
            }
            else
            {
                b = 255;
            }

            int i = y * width + x;

            rgb_to_pixel(&bmp->pixels[i], r, g, b);
        }
    } 

}

// Step 5 functions
void bitmap_squash(struct bitmap *bmp)
{
    int width = bmp->width;
    int height = bmp->height;

    int new_width = width / 2;
    int new_height = height;

    int *new_pixels = (int *)malloc(new_width * new_height * sizeof(int));

    for(int y = 0; y < new_height; y++)
    {
        for(int x = 0; x < new_width; x++)
        {
            int x1 = x * 2;
            int x2 = x1 + 1; // Try adding 1, if doesn't work come back !!


            int i = y * width + x1;
            int i2 = y * width + x2;
            int left_pixel = bmp->pixels[i];
            int right_pixel = bmp->pixels[i2];

            int left_red, right_red, left_green, right_green, left_blue, right_blue;

            pixel_to_rgb(left_pixel, &left_red, &left_green, &left_blue);

            pixel_to_rgb(right_pixel, &right_red, &right_green, &right_blue);


            int average_red = (left_red + right_red) / 2;
            int average_green = (left_green + right_green) / 2;
            int average_blue = (left_blue + right_blue) / 2;

            new_pixels[y * new_width + x] = (average_red << 16) | (average_green) << 8 | average_blue;

        }

    }

            free(bmp->pixels);

            bmp->width = new_width;
            bmp->height = new_height;
            bmp->pixels = new_pixels;

}

void bitmap_mirror(struct bitmap *bmp)
{
    int width = bmp->width;
    int height = bmp->height;

    int new_width = width * 2;
    int new_height = height;

    int *new_pixels = (int*)malloc(new_width * new_height * sizeof(int));

    for(int y = 0; y < height; y++)
    {
        for(int x = 0; x < width; x++)
        {
            int i = y * width + x;

            int i2 = y * new_width + x;

            int mirror = (y * new_width + (new_width - 1 - x));

            new_pixels[i2] = bmp->pixels[i];
            new_pixels[mirror] = bmp->pixels[i];
        }

    }

    free(bmp->pixels);

    bmp->width = new_width;
    bmp->height = new_height;
    bmp->pixels = new_pixels;

}

// Extra credit functions
void bitmap_reflect(struct bitmap *bmp)
{
    // Delete this print when you fill in the code
    printf("bitmap_reflect() not yet implemented\n");
}

void bitmap_skew(struct bitmap *bmp)
{
    // Delete this print when you fill in the code
    printf("bitmap_skew() not yet implemented\n");
}

void bitmap_shrink(struct bitmap *bmp)
{
    // Delete this print when you fill in the code
    printf("bitmap_shrink() not yet implemented\n");
}

void bitmap_rotate(struct bitmap *bmp)
{
    // Delete this print when you fill in the code
    printf("bitmap_rotate() not yet implemented\n");
}

void do_main_menu()
{
    char input_filename[100];

    void *file;
    while (1)
    {
        printf("Enter input image (a .bmp file): ");
        scanf("%s", input_filename);
    
        file = map_file_for_reading(input_filename);
        if (file != NULL)
            break;

        printf("Unable to read file \"%s\". Please try again.\n\n", input_filename);
    }

    struct bitmap bmp;
    if (read_bitmap(file, &bmp) == -1)
    {
        printf("Unable to read bitmap from \"%s\".\n", input_filename);
        return;
    }

    char choice_str[20];
    char choice = '\0';

    while (choice != 'Q' && choice != 'q')
    {
        printf("Menu:\n");
        printf("\tG) Make grayscale\n");
        printf("\tP) Posterize\n");
        printf("\tU) Squash\n");
        printf("\tM) Mirror\n");
        printf("\tS) Save\n");
        printf("\tQ) Quit\n");
        printf("What would you like to do? ");
        scanf("%s", choice_str);
        choice = choice_str[0];

        if (choice == 'G' || choice == 'g')
        {
            printf("Grayscale selected\n\n");
            bitmap_to_grayscale(&bmp);
        }
        else if (choice == 'P' || choice == 'p')
        {
            printf("Posterize selected\n\n");
            bitmap_posterize(&bmp);
        }
        else if (choice == 'U' || choice == 'u')
        {
            printf("Squash selected\n\n");
            bitmap_squash(&bmp);
        }
        else if (choice == 'M' || choice == 'm')
        {
            printf("Mirror selected\n\n");
            bitmap_mirror(&bmp);
        }
        else if (choice == 'S' || choice == 's')
        {
            printf("Enter filename: ");
            char filename[100];
            scanf("%s", filename);
            printf("Saving to %s...\n", filename);
            void *output = map_file_for_writing(filename, bmp_file_size(&bmp));
            if (output)
            {
                write_bitmap(output, &bmp);
                munmap(output, bmp_file_size(&bmp));
                printf("Saved!\n\n");
                
            }
            else
            {
                printf("Unable to save to file.\n\n");
            }
        }
        else if (choice == 'Q' || choice == 'q')
        {
            printf("Bye!\n\n");
            return;
        }
        else
        {
            printf("Invalid option. Please try again!\n\n");
        }
    }
}
