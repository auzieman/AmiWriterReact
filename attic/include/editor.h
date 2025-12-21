#ifndef EDITOR_H
#define EDITOR_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Function declarations for text editor functionalities
void load_text(const char *filename);
void save_text(const char *filename);
void edit_text(const char *new_text);
void handle_user_input(char input);

// Additional functions for cursor and text manipulation
size_t get_cursor_pos(void);
void set_cursor_pos(size_t pos);
void insert_text(const char *text);
void delete_text(size_t length);
void initialize_editor(void);
void cleanup_editor(void);

#endif // EDITOR_H