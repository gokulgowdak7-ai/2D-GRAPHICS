#include "graphics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void demo_picture(Picture *pic)
{
    picture_add_rectangle(pic, 5, 3, 30, 10);
    picture_add_circle(pic, 50, 8, 6);
    picture_add_line(pic, 2, 18, 75, 18);
    picture_add_triangle(pic, 10, 20, 25, 12, 40, 20);

    printf("Demo picture (stdout display):\n\n");
    picture_display(pic);
    printf("\nObject ids: rectangle=1 circle=2 line=3 triangle=4\n");
}

static int run_demo_mode(void)
{
    Picture pic;

    if (picture_create(&pic, CANVAS_DEFAULT_WIDTH, CANVAS_DEFAULT_HEIGHT) != 0) {
        fprintf(stderr, "Failed to create picture.\n");
        return 1;
    }

    demo_picture(&pic);
    picture_destroy(&pic);
    return 0;
}

int main(int argc, char *argv[])
{
    Picture pic;

    if (argc > 1 && argv[1][0] == '-' && argv[1][1] == 'd') {
        return run_demo_mode();
    }

    if (picture_create(&pic, CANVAS_DEFAULT_WIDTH, CANVAS_DEFAULT_HEIGHT) != 0) {
        fprintf(stderr, "Failed to create picture.\n");
        return 1;
    }

    /* Seed canvas with a welcome frame */
    picture_add_rectangle(&pic, 1, 1, pic.width - 2, pic.height - 2);

    if (argc > 1 && strcmp(argv[1], "--text") == 0) {
        run_text_editor(&pic);
    } else if (run_editor(&pic) != 0) {
        picture_destroy(&pic);
        return 1;
    }

    printf("Final picture:\n\n");
    picture_display(&pic);

    picture_destroy(&pic);
    return 0;
}
