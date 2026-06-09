#include "graphics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int clamp_coord(int value, int max)
{
    if (value < 0) {
        return 0;
    }
    if (value >= max) {
        return max - 1;
    }
    return value;
}

static char line_char(int x0, int y0, int x1, int y1)
{
    int dx = x1 - x0;
    int dy = y1 - y0;

    if (dx < 0) {
        dx = -dx;
    }
    if (dy < 0) {
        dy = -dy;
    }

    if (dy == 0) {
        return '_';
    }
    if (dx == 0) {
        return '*';
    }
    return '*';
}

int picture_create(Picture *pic, int width, int height)
{
    int y;

    if (!pic || width <= 0 || height <= 0) {
        return -1;
    }

    pic->width = width;
    pic->height = height;
    pic->shape_count = 0;
    pic->next_id = 1;

    pic->grid = (char **)malloc((size_t)height * sizeof(char *));
    if (!pic->grid) {
        return -1;
    }

    for (y = 0; y < height; y++) {
        pic->grid[y] = (char *)malloc((size_t)width * sizeof(char));
        if (!pic->grid[y]) {
            while (--y >= 0) {
                free(pic->grid[y]);
            }
            free(pic->grid);
            pic->grid = NULL;
            return -1;
        }
        memset(pic->grid[y], ' ', (size_t)width);
    }

    return 0;
}

void picture_destroy(Picture *pic)
{
    int y;

    if (!pic || !pic->grid) {
        return;
    }

    for (y = 0; y < pic->height; y++) {
        free(pic->grid[y]);
    }
    free(pic->grid);
    pic->grid = NULL;
    pic->width = 0;
    pic->height = 0;
    pic->shape_count = 0;
}

void picture_clear(Picture *pic)
{
    int y;

    if (!pic || !pic->grid) {
        return;
    }

    for (y = 0; y < pic->height; y++) {
        memset(pic->grid[y], ' ', (size_t)pic->width);
    }
}

void draw_pixel(Picture *pic, int x, int y, char ch)
{
    if (!pic || !pic->grid) {
        return;
    }
    if (x < 0 || x >= pic->width || y < 0 || y >= pic->height) {
        return;
    }
    pic->grid[y][x] = ch;
}

void draw_line(Picture *pic, int x1, int y1, int x2, int y2)
{
    int dx;
    int dy;
    int sx;
    int sy;
    int err;
    int err2;
    int x;
    int y;
    char ch;

    if (!pic) {
        return;
    }

    x = x1;
    y = y1;
    dx = abs(x2 - x1);
    dy = abs(y2 - y1);
    sx = (x1 < x2) ? 1 : -1;
    sy = (y1 < y2) ? 1 : -1;
    err = dx - dy;
    ch = line_char(x1, y1, x2, y2);

    for (;;) {
        draw_pixel(pic, x, y, ch);

        if (x == x2 && y == y2) {
            break;
        }

        err2 = 2 * err;
        if (err2 > -dy) {
            err -= dy;
            x += sx;
        }
        if (err2 < dx) {
            err += dx;
            y += sy;
        }
    }
}

void draw_rectangle(Picture *pic, int x, int y, int width, int height)
{
    int x2;
    int y2;
    int i;

    if (!pic || width <= 0 || height <= 0) {
        return;
    }

    x = clamp_coord(x, pic->width);
    y = clamp_coord(y, pic->height);
    x2 = x + width - 1;
    y2 = y + height - 1;

    if (x2 >= pic->width) {
        x2 = pic->width - 1;
    }
    if (y2 >= pic->height) {
        y2 = pic->height - 1;
    }

    for (i = x; i <= x2; i++) {
        draw_pixel(pic, i, y, (i == x || i == x2) ? '*' : '_');
        draw_pixel(pic, i, y2, (i == x || i == x2) ? '*' : '_');
    }

    for (i = y + 1; i < y2; i++) {
        draw_pixel(pic, x, i, '*');
        draw_pixel(pic, x2, i, '*');
    }
}

void draw_circle(Picture *pic, int cx, int cy, int radius)
{
    int x;
    int y;
    int d;

    if (!pic || radius <= 0) {
        return;
    }

    x = 0;
    y = radius;
    d = 3 - 2 * radius;

    while (x <= y) {
        draw_pixel(pic, cx + x, cy + y, '*');
        draw_pixel(pic, cx - x, cy + y, '*');
        draw_pixel(pic, cx + x, cy - y, '*');
        draw_pixel(pic, cx - x, cy - y, '*');
        draw_pixel(pic, cx + y, cy + x, '*');
        draw_pixel(pic, cx - y, cy + x, '*');
        draw_pixel(pic, cx + y, cy - x, '*');
        draw_pixel(pic, cx - y, cy - x, '*');

        if (d < 0) {
            d = d + 4 * x + 6;
        } else {
            d = d + 4 * (x - y) + 10;
            y--;
        }
        x++;
    }
}

void draw_triangle(Picture *pic, int x1, int y1, int x2, int y2, int x3, int y3)
{
    if (!pic) {
        return;
    }

    draw_line(pic, x1, y1, x2, y2);
    draw_line(pic, x2, y2, x3, y3);
    draw_line(pic, x3, y3, x1, y1);
}

static int add_shape(Picture *pic, ShapeType type)
{
    Shape *shape;

    if (!pic || pic->shape_count >= MAX_SHAPES) {
        return -1;
    }

    shape = &pic->shapes[pic->shape_count++];
    shape->id = pic->next_id++;
    shape->type = type;
    return shape->id;
}

int picture_add_line(Picture *pic, int x1, int y1, int x2, int y2)
{
    int id = add_shape(pic, SHAPE_LINE);

    if (id < 0) {
        return -1;
    }

    pic->shapes[pic->shape_count - 1].data.line.x1 = x1;
    pic->shapes[pic->shape_count - 1].data.line.y1 = y1;
    pic->shapes[pic->shape_count - 1].data.line.x2 = x2;
    pic->shapes[pic->shape_count - 1].data.line.y2 = y2;
    picture_redraw(pic);
    return id;
}

int picture_add_rectangle(Picture *pic, int x, int y, int width, int height)
{
    int id = add_shape(pic, SHAPE_RECTANGLE);

    if (id < 0) {
        return -1;
    }

    pic->shapes[pic->shape_count - 1].data.rect.x = x;
    pic->shapes[pic->shape_count - 1].data.rect.y = y;
    pic->shapes[pic->shape_count - 1].data.rect.width = width;
    pic->shapes[pic->shape_count - 1].data.rect.height = height;
    picture_redraw(pic);
    return id;
}

int picture_add_circle(Picture *pic, int cx, int cy, int radius)
{
    int id = add_shape(pic, SHAPE_CIRCLE);

    if (id < 0) {
        return -1;
    }

    pic->shapes[pic->shape_count - 1].data.circle.cx = cx;
    pic->shapes[pic->shape_count - 1].data.circle.cy = cy;
    pic->shapes[pic->shape_count - 1].data.circle.radius = radius;
    picture_redraw(pic);
    return id;
}

int picture_add_triangle(Picture *pic, int x1, int y1, int x2, int y2,
                           int x3, int y3)
{
    int id = add_shape(pic, SHAPE_TRIANGLE);

    if (id < 0) {
        return -1;
    }

    pic->shapes[pic->shape_count - 1].data.triangle.x1 = x1;
    pic->shapes[pic->shape_count - 1].data.triangle.y1 = y1;
    pic->shapes[pic->shape_count - 1].data.triangle.x2 = x2;
    pic->shapes[pic->shape_count - 1].data.triangle.y2 = y2;
    pic->shapes[pic->shape_count - 1].data.triangle.x3 = x3;
    pic->shapes[pic->shape_count - 1].data.triangle.y3 = y3;
    picture_redraw(pic);
    return id;
}

const Shape *picture_find_object(const Picture *pic, int id)
{
    int i;

    if (!pic) {
        return NULL;
    }

    for (i = 0; i < pic->shape_count; i++) {
        if (pic->shapes[i].id == id) {
            return &pic->shapes[i];
        }
    }
    return NULL;
}

int picture_delete_object(Picture *pic, int id)
{
    int i;
    int found = 0;

    if (!pic) {
        return -1;
    }

    for (i = 0; i < pic->shape_count; i++) {
        if (pic->shapes[i].id == id) {
            found = 1;
            break;
        }
    }

    if (!found) {
        return -1;
    }

    for (; i < pic->shape_count - 1; i++) {
        pic->shapes[i] = pic->shapes[i + 1];
    }
    pic->shape_count--;
    picture_redraw(pic);
    return 0;
}

static Shape *find_mutable_shape(Picture *pic, int id, ShapeType expected)
{
    int i;

    for (i = 0; i < pic->shape_count; i++) {
        if (pic->shapes[i].id == id) {
            if (pic->shapes[i].type != expected) {
                return NULL;
            }
            return &pic->shapes[i];
        }
    }
    return NULL;
}

int picture_modify_line(Picture *pic, int id, int x1, int y1, int x2, int y2)
{
    Shape *shape = find_mutable_shape(pic, id, SHAPE_LINE);

    if (!shape) {
        return -1;
    }

    shape->data.line.x1 = x1;
    shape->data.line.y1 = y1;
    shape->data.line.x2 = x2;
    shape->data.line.y2 = y2;
    picture_redraw(pic);
    return 0;
}

int picture_modify_rectangle(Picture *pic, int id, int x, int y, int width, int height)
{
    Shape *shape = find_mutable_shape(pic, id, SHAPE_RECTANGLE);

    if (!shape) {
        return -1;
    }

    shape->data.rect.x = x;
    shape->data.rect.y = y;
    shape->data.rect.width = width;
    shape->data.rect.height = height;
    picture_redraw(pic);
    return 0;
}

int picture_modify_circle(Picture *pic, int id, int cx, int cy, int radius)
{
    Shape *shape = find_mutable_shape(pic, id, SHAPE_CIRCLE);

    if (!shape) {
        return -1;
    }

    shape->data.circle.cx = cx;
    shape->data.circle.cy = cy;
    shape->data.circle.radius = radius;
    picture_redraw(pic);
    return 0;
}

int picture_modify_triangle(Picture *pic, int id, int x1, int y1, int x2, int y2,
                             int x3, int y3)
{
    Shape *shape = find_mutable_shape(pic, id, SHAPE_TRIANGLE);

    if (!shape) {
        return -1;
    }

    shape->data.triangle.x1 = x1;
    shape->data.triangle.y1 = y1;
    shape->data.triangle.x2 = x2;
    shape->data.triangle.y2 = y2;
    shape->data.triangle.x3 = x3;
    shape->data.triangle.y3 = y3;
    picture_redraw(pic);
    return 0;
}

static void draw_shape(Picture *pic, const Shape *shape)
{
    switch (shape->type) {
    case SHAPE_LINE:
        draw_line(pic,
                  shape->data.line.x1, shape->data.line.y1,
                  shape->data.line.x2, shape->data.line.y2);
        break;
    case SHAPE_RECTANGLE:
        draw_rectangle(pic,
                       shape->data.rect.x, shape->data.rect.y,
                       shape->data.rect.width, shape->data.rect.height);
        break;
    case SHAPE_CIRCLE:
        draw_circle(pic,
                    shape->data.circle.cx, shape->data.circle.cy,
                    shape->data.circle.radius);
        break;
    case SHAPE_TRIANGLE:
        draw_triangle(pic,
                      shape->data.triangle.x1, shape->data.triangle.y1,
                      shape->data.triangle.x2, shape->data.triangle.y2,
                      shape->data.triangle.x3, shape->data.triangle.y3);
        break;
    }
}

void picture_redraw(Picture *pic)
{
    int i;

    if (!pic) {
        return;
    }

    picture_clear(pic);
    for (i = 0; i < pic->shape_count; i++) {
        draw_shape(pic, &pic->shapes[i]);
    }
}

void picture_display(const Picture *pic)
{
    int y;

    if (!pic || !pic->grid) {
        return;
    }

    putchar('+');
    for (y = 0; y < pic->width; y++) {
        putchar('-');
    }
    putchar('+');
    putchar('\n');

    for (y = 0; y < pic->height; y++) {
        putchar('|');
        fwrite(pic->grid[y], 1, (size_t)pic->width, stdout);
        putchar('|');
        putchar('\n');
    }

    putchar('+');
    for (y = 0; y < pic->width; y++) {
        putchar('-');
    }
    putchar('+');
    putchar('\n');
}
