#include "graphics.h"

#include <stdio.h>
#include <stdlib.h>

static int read_int(const char *prompt, int *value)
{
    char buf[64];

    printf("%s: ", prompt);
    if (!fgets(buf, sizeof(buf), stdin)) {
        return -1;
    }
    if (buf[0] == '\n') {
        return -1;
    }
    *value = atoi(buf);
    return 0;
}

static void print_menu(void)
{
    printf("\n--- 2D Graphics Editor ---\n");
    printf("1. Add shape\n");
    printf("2. Delete shape\n");
    printf("3. Modify shape\n");
    printf("4. Display picture\n");
    printf("5. List objects\n");
    printf("6. Clear canvas\n");
    printf("7. Quit\n");
    printf("Choice: ");
}

static void list_objects(const Picture *pic)
{
    int i;

    printf("\nObjects:\n");
    if (pic->shape_count == 0) {
        printf("  (none)\n");
        return;
    }

    for (i = 0; i < pic->shape_count; i++) {
        const Shape *s = &pic->shapes[i];

        switch (s->type) {
        case SHAPE_LINE:
            printf("  %d line (%d,%d)-(%d,%d)\n", s->id,
                   s->data.line.x1, s->data.line.y1,
                   s->data.line.x2, s->data.line.y2);
            break;
        case SHAPE_RECTANGLE:
            printf("  %d rectangle (%d,%d) %dx%d\n", s->id,
                   s->data.rect.x, s->data.rect.y,
                   s->data.rect.width, s->data.rect.height);
            break;
        case SHAPE_CIRCLE:
            printf("  %d circle center(%d,%d) r=%d\n", s->id,
                   s->data.circle.cx, s->data.circle.cy,
                   s->data.circle.radius);
            break;
        case SHAPE_TRIANGLE:
            printf("  %d triangle (%d,%d)(%d,%d)(%d,%d)\n", s->id,
                   s->data.triangle.x1, s->data.triangle.y1,
                   s->data.triangle.x2, s->data.triangle.y2,
                   s->data.triangle.x3, s->data.triangle.y3);
            break;
        }
    }
}

static void action_add(Picture *pic)
{
    int type;
    int v[8];
    int id;

    printf("Shape type: 1=line 2=rectangle 3=circle 4=triangle\n");
    if (read_int("Type", &type)) {
        return;
    }

    switch (type) {
    case 1:
        if (read_int("x1", &v[0]) || read_int("y1", &v[1]) ||
            read_int("x2", &v[2]) || read_int("y2", &v[3])) {
            return;
        }
        id = picture_add_line(pic, v[0], v[1], v[2], v[3]);
        break;
    case 2:
        if (read_int("x", &v[0]) || read_int("y", &v[1]) ||
            read_int("width", &v[2]) || read_int("height", &v[3])) {
            return;
        }
        id = picture_add_rectangle(pic, v[0], v[1], v[2], v[3]);
        break;
    case 3:
        if (read_int("center x", &v[0]) || read_int("center y", &v[1]) ||
            read_int("radius", &v[2])) {
            return;
        }
        id = picture_add_circle(pic, v[0], v[1], v[2]);
        break;
    case 4:
        if (read_int("x1", &v[0]) || read_int("y1", &v[1]) ||
            read_int("x2", &v[2]) || read_int("y2", &v[3]) ||
            read_int("x3", &v[4]) || read_int("y3", &v[5])) {
            return;
        }
        id = picture_add_triangle(pic, v[0], v[1], v[2], v[3], v[4], v[5]);
        break;
    default:
        printf("Invalid type.\n");
        return;
    }

    printf(id < 0 ? "Add failed.\n" : "Added object id %d.\n", id);
}

static int read_id(const Picture *pic, int *id)
{
    const Shape *shape;

    if (read_int("Object id", id)) {
        return -1;
    }
    shape = picture_find_object(pic, *id);
    if (!shape) {
        printf("Object %d not found.\n", *id);
        return -1;
    }
    return 0;
}

static void action_modify(Picture *pic)
{
    int id;
    const Shape *shape;
    int v[8];
    int ok = 0;

    if (read_id(pic, &id)) {
        return;
    }

    shape = picture_find_object(pic, id);

    switch (shape->type) {
    case SHAPE_LINE:
        if (!read_int("x1", &v[0]) && !read_int("y1", &v[1]) &&
            !read_int("x2", &v[2]) && !read_int("y2", &v[3])) {
            ok = picture_modify_line(pic, id, v[0], v[1], v[2], v[3]) == 0;
        }
        break;
    case SHAPE_RECTANGLE:
        if (!read_int("x", &v[0]) && !read_int("y", &v[1]) &&
            !read_int("width", &v[2]) && !read_int("height", &v[3])) {
            ok = picture_modify_rectangle(pic, id, v[0], v[1], v[2], v[3]) == 0;
        }
        break;
    case SHAPE_CIRCLE:
        if (!read_int("center x", &v[0]) && !read_int("center y", &v[1]) &&
            !read_int("radius", &v[2])) {
            ok = picture_modify_circle(pic, id, v[0], v[1], v[2]) == 0;
        }
        break;
    case SHAPE_TRIANGLE:
        if (!read_int("x1", &v[0]) && !read_int("y1", &v[1]) &&
            !read_int("x2", &v[2]) && !read_int("y2", &v[3]) &&
            !read_int("x3", &v[4]) && !read_int("y3", &v[5])) {
            ok = picture_modify_triangle(pic, id, v[0], v[1], v[2], v[3], v[4], v[5]) == 0;
        }
        break;
    }

    printf(ok ? "Object updated.\n" : "Modify failed.\n");
}

int run_text_editor(Picture *pic)
{
    int choice;

    for (;;) {
        print_menu();
        if (scanf("%d", &choice) != 1) {
            break;
        }
        while (getchar() != '\n') {
            /* discard rest of line */
        }

        switch (choice) {
        case 1:
            action_add(pic);
            break;
        case 2: {
            int id;
            if (!read_id(pic, &id)) {
                printf(picture_delete_object(pic, id) == 0
                           ? "Deleted.\n"
                           : "Delete failed.\n");
            }
            break;
        }
        case 3:
            action_modify(pic);
            break;
        case 4:
            picture_display(pic);
            break;
        case 5:
            list_objects(pic);
            break;
        case 6:
            pic->shape_count = 0;
            picture_redraw(pic);
            printf("Canvas cleared.\n");
            break;
        case 7:
            return 0;
        default:
            printf("Invalid choice.\n");
            break;
        }
    }

    return 0;
}
