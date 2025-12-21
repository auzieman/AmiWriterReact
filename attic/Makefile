#ifndef SVG_EXPORT_H
#define SVG_EXPORT_H

#include "editor.h"

int aw_export_svg(const AW_Document *doc, const char *filename);

#endif

#include "svg_export.h"
#include <stdio.h>

int aw_export_svg(const AW_Document *doc, const char *filename) {
    FILE *f = fopen(filename, "w");
    if (!f) return 0;
    fprintf(f, "<svg xmlns='http://www.w3.org/2000/svg'>\n");
    for (int i = 0; i < doc->object_count; ++i) {
        AW_Object *obj = &doc->objects[i];
        switch (obj->type) {
            case AW_OBJ_TEXT:
                fprintf(f, "<text x='%d' y='%d' font-family='%s' font-size='%d'>%s</text>\n",
                        obj->data.text.x, obj->data.text.y,
                        obj->data.text.font, obj->data.text.font_size,
                        obj->data.text.text);
                break;
            case AW_OBJ_SHAPE:
                fprintf(f, "<rect x='%d' y='%d' width='%d' height='%d' style='fill:blue;'/>\n",
                        obj->data.shape.x, obj->data.shape.y,
                        obj->data.shape.width, obj->data.shape.height);
                break;
            case AW_OBJ_IMAGE:
                fprintf(f, "<image x='%d' y='%d' width='%d' height='%d' xlink:href='%s'/>\n",
                        obj->data.image.x, obj->data.image.y,
                        obj->data.image.width, obj->data.image.height,
                        obj->data.image.filename);
                break;
        }
    }
    fprintf(f, "</svg>\n");
    fclose(f);
    return 1;
}

CC = gcc
CFLAGS = -Iinclude -Wall -Wextra
SRC = src/main.c \
      src/editor/editor.c \
      src/toolbar/toolbar.c \
      src/statusline/statusline.c \
      src/arexx/arexx.c \
      src/mui/mui_helpers.c \
      src/svg/svg_export.c
OBJ = $(SRC:.c=.o)
TARGET = AmiWriter

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean