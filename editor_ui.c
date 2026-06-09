#include "graphics.h"

#include <curses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INPUT_BUF 32

static void draw_border(WINDOW *win, const char *title)
{
    int rows;
    int cols;
    int x;
    int len;

    getmaxyx(win, rows, cols);
    box(win, 0, 0);

    if (title) {
        len = (int)strlen(title);
        if (len + 4 < cols) {
            mvwprintw(win, 0, 2, " %s ", title);
        }
    }

    for (x = 1; x < cols - 1; x++) {
        mvwaddch(win, 2, x, ACS_HLINE);
    }
}

static int read_int(WINDOW *win, int row, int col, const char *prompt, int *value)
{
    char buf[INPUT_BUF];

    mvwprintw(win, row, col, "%-28s: ", prompt);
    echo();
    curs_set(1);
    wgetnstr(win, buf, (int)sizeof(buf) - 1);
    noecho();
    curs_set(0);

    if (buf[0] == '\0') {
        return -1;
    }

    *value = atoi(buf);
    return 0;
}

static const char *shape_name(ShapeType type)
{
    switch (type) {
    case SHAPE_LINE:       return "Line";
    case SHAPE_RECTANGLE:  return "Rectangle";
    case SHAPE_CIRCLE:     return "Circle";
    case SHAPE_TRIANGLE:   return "Triangle";
    default:               return "Unknown";
    }
}

static void list_objects(WINDOW *win, const Picture *pic, int start_row)
{
    int i;
    int row = start_row;

    wattron(win, A_BOLD);
    mvwprintw(win, row++, 2, "Objects (id : type : details)");
    wattroff(win, A_BOLD);

    if (pic->shape_count == 0) {
        mvwprintw(win, row++, 4, "(none)");
        return;
    }

    for (i = 0; i < pic->shape_count && row < LINES - 4; i++) {
        const Shape *s = &pic->shapes[i];

        switch (s->type) {
        case SHAPE_LINE:
            mvwprintw(win, row++, 4, "%d : Line : (%d,%d)-(%d,%d)",
                      s->id,
                      s->data.line.x1, s->data.line.y1,
                      s->data.line.x2, s->data.line.y2);
            break;
        case SHAPE_RECTANGLE:
            mvwprintw(win, row++, 4, "%d : Rect : (%d,%d) %dx%d",
                      s->id,
                      s->data.rect.x, s->data.rect.y,
                      s->data.rect.width, s->data.rect.height);
            break;
        case SHAPE_CIRCLE:
            mvwprintw(win, row++, 4, "%d : Circle : center(%d,%d) r=%d",
                      s->id,
                      s->data.circle.cx, s->data.circle.cy,
                      s->data.circle.radius);
            break;
        case SHAPE_TRIANGLE:
            mvwprintw(win, row++, 4, "%d : Triangle : (%d,%d)(%d,%d)(%d,%d)",
                      s->id,
                      s->data.triangle.x1, s->data.triangle.y1,
                      s->data.triangle.x2, s->data.triangle.y2,
                      s->data.triangle.x3, s->data.triangle.y3);
            break;
        }
    }
}

static void render_canvas(WINDOW *win, const Picture *pic)
{
    int y;
    int max_y;
    int max_x;
    int canvas_rows;
    int canvas_cols;

    getmaxyx(win, max_y, max_x);
    werase(win);
    draw_border(win, "Canvas");

    canvas_rows = pic->height;
    if (canvas_rows > max_y - 4) {
        canvas_rows = max_y - 4;
    }
    canvas_cols = pic->width;
    if (canvas_cols > max_x - 4) {
        canvas_cols = max_x - 4;
    }

    for (y = 0; y < canvas_rows; y++) {
        mvwprintw(win, 2 + y, 2, "%.*s", canvas_cols, pic->grid[y]);
    }

    wrefresh(win);
}

static int prompt_menu(WINDOW *win, const char *title, const char *const *items, int count)
{
    int choice = 0;
    int key;
    int i;

    werase(win);
    draw_border(win, title);

    for (i = 0; i < count; i++) {
        mvwprintw(win, 3 + i, 4, "%d. %s", i + 1, items[i]);
    }
    mvwprintw(win, 3 + count + 1, 4, "Use Up/Down or number keys, Enter to select");
    wrefresh(win);

    for (;;) {
        key = wgetch(win);

        if (key >= '1' && key < '1' + count) {
            return key - '1';
        }
        if (key == KEY_UP) {
            choice = (choice + count - 1) % count;
        } else if (key == KEY_DOWN) {
            choice = (choice + 1) % count;
        } else if (key == '\n' || key == KEY_ENTER) {
            return choice;
        } else if (key == 27) {
            return -1;
        }

        for (i = 0; i < count; i++) {
            if (i == choice) {
                wattron(win, A_REVERSE);
            }
            mvwprintw(win, 3 + i, 2, ">");
            if (i == choice) {
                wattroff(win, A_REVERSE);
            } else {
                mvwprintw(win, 3 + i, 2, " ");
            }
        }
        wrefresh(win);
    }
}

static int read_object_id(WINDOW *win, const Picture *pic)
{
    int id;
    const Shape *shape;

    if (read_int(win, 5, 4, "Object id", &id) != 0) {
        return -1;
    }

    shape = picture_find_object(pic, id);
    if (!shape) {
        mvwprintw(win, 7, 4, "No object with id %d.", id);
        wrefresh(win);
        wgetch(win);
        return -1;
    }

    return id;
}

static void action_add_shape(WINDOW *menu, Picture *pic)
{
    static const char *add_items[] = {
        "Line",
        "Rectangle",
        "Circle",
        "Triangle"
    };
    int choice;
    int v[8];
    int id;

    choice = prompt_menu(menu, "Add Shape", add_items, 4);
    if (choice < 0) {
        return;
    }

    werase(menu);
    draw_border(menu, "Add Shape");

    switch (choice) {
    case 0:
        if (read_int(menu, 4, 4, "x1", &v[0]) ||
            read_int(menu, 5, 4, "y1", &v[1]) ||
            read_int(menu, 6, 4, "x2", &v[2]) ||
            read_int(menu, 7, 4, "y2", &v[3])) {
            return;
        }
        id = picture_add_line(pic, v[0], v[1], v[2], v[3]);
        break;
    case 1:
        if (read_int(menu, 4, 4, "x", &v[0]) ||
            read_int(menu, 5, 4, "y", &v[1]) ||
            read_int(menu, 6, 4, "width", &v[2]) ||
            read_int(menu, 7, 4, "height", &v[3])) {
            return;
        }
        id = picture_add_rectangle(pic, v[0], v[1], v[2], v[3]);
        break;
    case 2:
        if (read_int(menu, 4, 4, "center x", &v[0]) ||
            read_int(menu, 5, 4, "center y", &v[1]) ||
            read_int(menu, 6, 4, "radius", &v[2])) {
            return;
        }
        id = picture_add_circle(pic, v[0], v[1], v[2]);
        break;
    default:
        if (read_int(menu, 4, 4, "x1", &v[0]) ||
            read_int(menu, 5, 4, "y1", &v[1]) ||
            read_int(menu, 6, 4, "x2", &v[2]) ||
            read_int(menu, 7, 4, "y2", &v[3]) ||
            read_int(menu, 8, 4, "x3", &v[4]) ||
            read_int(menu, 9, 4, "y3", &v[5])) {
            return;
        }
        id = picture_add_triangle(pic, v[0], v[1], v[2], v[3], v[4], v[5]);
        break;
    }

    if (id < 0) {
        mvwprintw(menu, 12, 4, "Failed to add shape (canvas full?).");
    } else {
        mvwprintw(menu, 12, 4, "Added shape with id %d.", id);
    }
    wrefresh(menu);
    wgetch(menu);
}

static void action_delete_shape(WINDOW *menu, Picture *pic)
{
    int id;
    int result;

    werase(menu);
    draw_border(menu, "Delete Shape");
    id = read_object_id(menu, pic);
    if (id < 0) {
        return;
    }

    result = picture_delete_object(pic, id);
    mvwprintw(menu, 9, 4, result == 0 ? "Deleted object %d." : "Delete failed.", id);
    wrefresh(menu);
    wgetch(menu);
}

static void action_modify_shape(WINDOW *menu, Picture *pic)
{
    int id;
    const Shape *shape;
    int v[8];
    int result = -1;

    werase(menu);
    draw_border(menu, "Modify Shape");
    id = read_object_id(menu, pic);
    if (id < 0) {
        return;
    }

    shape = picture_find_object(pic, id);
    mvwprintw(menu, 7, 4, "Editing %s (id %d)", shape_name(shape->type), id);

    switch (shape->type) {
    case SHAPE_LINE:
        if (!read_int(menu, 9, 4, "x1", &v[0]) &&
            !read_int(menu, 10, 4, "y1", &v[1]) &&
            !read_int(menu, 11, 4, "x2", &v[2]) &&
            !read_int(menu, 12, 4, "y2", &v[3])) {
            result = picture_modify_line(pic, id, v[0], v[1], v[2], v[3]);
        }
        break;
    case SHAPE_RECTANGLE:
        if (!read_int(menu, 9, 4, "x", &v[0]) &&
            !read_int(menu, 10, 4, "y", &v[1]) &&
            !read_int(menu, 11, 4, "width", &v[2]) &&
            !read_int(menu, 12, 4, "height", &v[3])) {
            result = picture_modify_rectangle(pic, id, v[0], v[1], v[2], v[3]);
        }
        break;
    case SHAPE_CIRCLE:
        if (!read_int(menu, 9, 4, "center x", &v[0]) &&
            !read_int(menu, 10, 4, "center y", &v[1]) &&
            !read_int(menu, 11, 4, "radius", &v[2])) {
            result = picture_modify_circle(pic, id, v[0], v[1], v[2]);
        }
        break;
    case SHAPE_TRIANGLE:
        if (!read_int(menu, 9, 4, "x1", &v[0]) &&
            !read_int(menu, 10, 4, "y1", &v[1]) &&
            !read_int(menu, 11, 4, "x2", &v[2]) &&
            !read_int(menu, 12, 4, "y2", &v[3]) &&
            !read_int(menu, 13, 4, "x3", &v[4]) &&
            !read_int(menu, 14, 4, "y3", &v[5])) {
            result = picture_modify_triangle(pic, id, v[0], v[1], v[2], v[3], v[4], v[5]);
        }
        break;
    }

    mvwprintw(menu, 16, 4, result == 0 ? "Object updated." : "Modify failed.");
    wrefresh(menu);
    wgetch(menu);
}

static void action_list_objects(WINDOW *menu, const Picture *pic)
{
    werase(menu);
    draw_border(menu, "Object List");
    list_objects(menu, pic, 3);
    wrefresh(menu);
    wgetch(menu);
}

int run_editor(Picture *pic)
{
    static const char *main_items[] = {
        "Add shape",
        "Delete shape",
        "Modify shape",
        "List objects",
        "Clear canvas",
        "Quit"
    };
    WINDOW *canvas_win;
    WINDOW *menu_win;
    int choice;

    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);

    canvas_win = newwin(LINES, COLS * 2 / 3, 0, 0);
    menu_win = newwin(LINES, COLS - (COLS * 2 / 3), 0, COLS * 2 / 3);
    keypad(canvas_win, TRUE);
    keypad(menu_win, TRUE);

    render_canvas(canvas_win, pic);

    for (;;) {
        choice = prompt_menu(menu_win, "2D Editor", main_items, 6);
        if (choice < 0 || choice == 5) {
            break;
        }

        switch (choice) {
        case 0:
            action_add_shape(menu_win, pic);
            break;
        case 1:
            action_delete_shape(menu_win, pic);
            break;
        case 2:
            action_modify_shape(menu_win, pic);
            break;
        case 3:
            action_list_objects(menu_win, pic);
            break;
        case 4:
            pic->shape_count = 0;
            picture_redraw(pic);
            werase(menu_win);
            mvwprintw(menu_win, 3, 4, "Canvas cleared.");
            wrefresh(menu_win);
            wgetch(menu_win);
            break;
        }

        render_canvas(canvas_win, pic);
    }

    delwin(canvas_win);
    delwin(menu_win);
    endwin();
    return 0;
}
