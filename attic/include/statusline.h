#ifndef STATUSLINE_H
#define STATUSLINE_H

void update_status_line(const char *filename, int cursor_x, int cursor_y, const char *message);
void clear_status_line(void);

#endif // STATUSLINE_H