#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <stddef.h>

#define CANVAS_DEFAULT_WIDTH  80
#define CANVAS_DEFAULT_HEIGHT 24
#define MAX_SHAPES            64

typedef enum {
    SHAPE_LINE,
    SHAPE_RECTANGLE,
    SHAPE_CIRCLE,
    SHAPE_TRIANGLE
} ShapeType;

typedef struct {
    int x1, y1, x2, y2;
} LineData;

typedef struct {
    int x, y, width, height;
} RectData;

typedef struct {
    int cx, cy, radius;
} CircleData;

typedef struct {
    int x1, y1, x2, y2, x3, y3;
} TriangleData;

typedef struct {
    int id;
    ShapeType type;
    union {
        LineData line;
        RectData rect;
        CircleData circle;
        TriangleData triangle;
    } data;
} Shape;

typedef struct {
    char **grid;
    int width;
    int height;
    Shape shapes[MAX_SHAPES];
    int shape_count;
    int next_id;
} Picture;

/* Canvas lifecycle */
int  picture_create(Picture *pic, int width, int height);
void picture_destroy(Picture *pic);
void picture_clear(Picture *pic);

/* Primitive drawing (directly onto grid) */
void draw_pixel(Picture *pic, int x, int y, char ch);
void draw_line(Picture *pic, int x1, int y1, int x2, int y2);
void draw_rectangle(Picture *pic, int x, int y, int width, int height);
void draw_circle(Picture *pic, int cx, int cy, int radius);
void draw_triangle(Picture *pic, int x1, int y1, int x2, int y2, int x3, int y3);

/* Object management */
int  picture_add_line(Picture *pic, int x1, int y1, int x2, int y2);
int  picture_add_rectangle(Picture *pic, int x, int y, int width, int height);
int  picture_add_circle(Picture *pic, int cx, int cy, int radius);
int  picture_add_triangle(Picture *pic, int x1, int y1, int x2, int y2,
                           int x3, int y3);

int  picture_delete_object(Picture *pic, int id);
const Shape *picture_find_object(const Picture *pic, int id);

int  picture_modify_line(Picture *pic, int id, int x1, int y1, int x2, int y2);
int  picture_modify_rectangle(Picture *pic, int id, int x, int y, int width, int height);
int  picture_modify_circle(Picture *pic, int id, int cx, int cy, int radius);
int  picture_modify_triangle(Picture *pic, int id, int x1, int y1, int x2, int y2,
                              int x3, int y3);

void picture_redraw(Picture *pic);
void picture_display(const Picture *pic);

/* Interactive editors */
int run_editor(Picture *pic);      /* ncurses UI */
int run_text_editor(Picture *pic); /* stdin/stdout fallback */

#endif /* GRAPHICS_H */
