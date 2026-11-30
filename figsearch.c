#include <complex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { ERR, HELP, TEST, HLINE, VLINE, SQUARE } ArgStatus;
typedef struct {
    int columns;
    int rows;
    int *pixels;
} Image;
typedef struct {
    int row;
    int col;
} Coord;

ArgStatus get_arg_status(int argc, char **argv) {

    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        return HELP;
    }

    if (argc != 3) {
        return ERR;
    }

    if (strcmp(argv[1], "test") == 0) {
        return TEST;
    }

    if (strcmp(argv[1], "hline") == 0) {
        return HLINE;
    }

    if (strcmp(argv[1], "vline") == 0) {
        return VLINE;
    }

    if (strcmp(argv[1], "square") == 0) {
        return SQUARE;
    }

    return ERR;
}

// TODO: rozdelit na validacni fnkci
int load_image(Image *image, FILE *file) {
    int n_rows, n_cols;

    if (!fscanf(file, "%d", &n_rows) || !fscanf(file, "%d", &n_cols)) {
        return 1;
    }

    if (n_rows <= 0 || n_cols <= 0) {
        return 1;
    }

    image->columns = n_cols;
    image->rows = n_rows;

    int image_size = n_rows * n_cols;

    int *pixels = malloc(image_size * sizeof(int));
    if (pixels == NULL) {
        return 1;
    }
    image->pixels = pixels;

    int pixel;
    int retVal = 0;
    for (int pixelIdx = 0; pixelIdx < image_size; pixelIdx++) {
        retVal = fscanf(file, "%d", &pixel);
        if (retVal == 0) {
            return 1;
        }

        if (retVal == EOF) {
            return 1;
        }

        if (pixel != 0 && pixel != 1) {
            return 1;
        }

        pixels[pixelIdx] = pixel;
    }

    char tmp;
    // check if the file doesnt contain more chars than specified
    if (fscanf(file, " %c", &tmp) > 0) {
        return 1;
    }

    return 0;
}

void print_help() {
    printf("Usage:\n");
    printf("./figsearch <OPTION> [FILE]\n");
    printf("OPTION:\n");
    printf("--help     Displays usage information.\n");
    printf("test       Checks if the provided image is valid.\n");
    printf("hline      Finds and prints the start and end coordinates of the first longest horizontal line.\n");
    printf("vline      Finds and prints the start and end coordinates of the first longest vertical line.\n");
    printf("square     Finds and prints the start and end coordinates of the first largest square.\n");
    printf("FILE:\n");
    printf("Path to the file containing a bitmap definition of a monochromatic image (0 - white, 1 - black).\n");
}

int pixel_at(Image *image, int rowIdx, int colIdx) {
    if (rowIdx < 0 || colIdx < 0) {
        return -1;
    }

    if (rowIdx >= image->rows || colIdx >= image->columns) {
        return -1;
    }

    return image->pixels[rowIdx * image->columns + colIdx];
}

int find_hline(Image *image, Coord *start, Coord *end) {
    int max_len = 0;
    int pixel;
    int current_len = 0;
    Coord current_start = {.row = 0, .col = 0};
    for (int row = 0; row < image->rows; row++) {
        current_len = 0;
        current_start.row = row;
        current_start.col = 0;
        for (int col = 0; col < image->columns; col++) {
            if (max_len == image->columns) {
                return 0;
            }

            pixel = pixel_at(image, row, col);

            if (pixel) {
                current_len++;
            }

            if (current_len > max_len) {
                max_len = current_len;
                end->col = col;
                end->row = row;
                start->col = current_start.col;
                start->row = current_start.row;
            }


            if (!pixel) {
                int remaining = image->columns - col - 1;
                // check if theres longer line possible
                if (remaining <= max_len) {
                    break;
                }
                current_start.col = col + 1;
                current_len = 0;
            }
        }
    }

    if (max_len == 0) {
        return 1;
    }

    return 0;
}

// TODO: zacatek musi byt nejvys
int find_vline(Image *image, Coord *start, Coord *end) {
    Coord current_start = {.row = 0, .col = 0};
    int pixel;
    int max_len = 0;
    int current_len = 0;
    for (int col = 0; col < image->columns; col++) {
        current_len = 0;
        current_start.col = col;
        current_start.row = 0;
        for (int row = 0; row < image->rows; row++) {
            if (max_len == image->rows) {
                return 0;
            }

            pixel = pixel_at(image, row, col);

            if (pixel) {
                current_len++;
            }

            if (current_len > max_len) {
                max_len = current_len;
                end->col = col;
                end->row = row;
                start->col = current_start.col;
                start->row = current_start.row;
            }

            if (current_len == max_len && current_start.row < start->row) {
                end->col = col;
                end->row = row;
                start->col = current_start.col;
                start->row = current_start.row;
            }

            if (!pixel) {
                int remaining = image->rows - row - 1;
                // check if theres longer line possible
                if (remaining <= max_len) {
                    break;
                }
                current_start.row = row + 1;
                current_len = 0;
            }
        }
    }

    if (max_len == 0) {
        return 1;
    }

    return 0;
}
//  TODO. square
//
int min(int a, int b) { return a > b ? b : a; }

// TODO: current_start/end asi jsou useless
//
int find_square_of_size(Image *image, Coord *start, Coord *end, int size) {
    int pixel;
    int current_len = 0;
    Coord current_start = {.row = 0, .col = 0};
    Coord current_end = {.row = 0, .col = 0};
    for (int row = 0; row < image->rows; row++) {
        for (int col = 0; col < image->columns; col++) {
            pixel = pixel_at(image, row, col);
            if (pixel) {
                if (current_len == 0) {
                    current_start.row = row;
                    current_start.col = col;
                    current_end.row = row + size - 1;
                    current_end.col = col + size - 1;
                }

                // check the pixels below the start
                if (pixel_at(image, current_start.row + current_len, current_start.col) != 1) {
                    current_len = 0;
                    col = current_start.col;
                    continue;
                }

                // check the pixels next to the ending corner
                if (pixel_at(image, current_end.row, current_end.col - current_len) != 1) {
                    current_len = 0;
                    col = current_start.col;
                    continue;
                }

                // check the pixels above the ending corner
                if (pixel_at(image, current_end.row - current_len, current_end.col) != 1) {
                    current_len = 0;
                    col = current_start.col;
                    continue;
                }
                current_len++;

                if (current_len == size) {
                    start->col = current_start.col;
                    start->row = current_start.row;
                    end->row = current_end.row;
                    end->col = current_end.col;
                    return 0;
                }
            }
            if (!pixel) {
                current_len = 0;
            }
        }
    }
    return 1;
}

int find_square(Image *image, Coord *start, Coord *end) {
    int max_side = min(image->rows, image->columns);
    int result;
    for (int goal = max_side; goal > 0; goal--) {
        result = find_square_of_size(image, start, end, goal);
        if (result == 0) {
            return 0;
        }
    }
    return 1;
}

void cleanup(Image *image, FILE *file) {
    free(image->pixels);
    fclose(file);
}


int main(int argc, char **argv) {
    ArgStatus arg_status = get_arg_status(argc, argv);
    if (arg_status == ERR) {
        fprintf(stderr, "Invalid arguments. Use \"./figsearch --help\" for usage information.\n");
        return 1;
    }

    if (arg_status == HELP) {
        print_help();
        return 0;
    }

    Image image = {.rows = 0, .columns = 0, .pixels = NULL};
    char *file_name = argv[2];
    FILE *file = fopen(file_name, "r");
    if (file == NULL) {
        fprintf(stderr, "Error reading image.\n");
        return 1;
    }
    int result = load_image(&image, file);

    if (arg_status == TEST) {
        cleanup(&image, file);
        if (result != 0) {
            fprintf(stderr, "Invalid\n");
            return 1;
        }
        printf("Valid\n");
    }

    if (result != 0) {
        cleanup(&image, file);
        fprintf(stderr, "Error loading image.\n");
        return 1;
    }

    Coord start = {.row = 0, .col = 0};
    Coord end = {.row = 0, .col = 0};
    if (arg_status == HLINE) {
        int result = find_hline(&image, &start, &end);
        cleanup(&image, file);
        if (result == 0) {
            printf("%d %d %d %d\n", start.row, start.col, end.row, end.col);
            return 0;
        }
        printf("Not found\n");
    }

    if (arg_status == VLINE) {
        int result = find_vline(&image, &start, &end);
        cleanup(&image, file);
        if (result == 0) {
            printf("%d %d %d %d\n", start.row, start.col, end.row, end.col);
            return 0;
        }
        printf("Not found\n");
    }

    if (arg_status == SQUARE) {
        int result = find_square(&image, &start, &end);
        cleanup(&image, file);
        if (result == 0) {
            printf("%d %d %d %d\n", start.row, start.col, end.row, end.col);
            return 0;
        }
        printf("Not found\n");
    }
    return 0;
}
