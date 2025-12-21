#include <stdio.h>
#include <string.h>
#include "statusline.h"

static char status_text[256];

void update_status_line(const char *file_name, int cursor_x, int cursor_y, const char *error_message) {
    if (error_message && strlen(error_message) > 0) {
        snprintf(status_text, sizeof(status_text), "Error: %s", error_message);
    } else if (file_name) {
        snprintf(status_text, sizeof(status_text), "File: %s | Cursor: (%d, %d)", file_name, cursor_x, cursor_y);
    } else {
        snprintf(status_text, sizeof(status_text), "Ready");
    }
}

const char* get_status_line() {
    return status_text;
}

void clear_status_line() {
    snprintf(status_text, sizeof(status_text), "Ready");
}