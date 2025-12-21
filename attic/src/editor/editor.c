#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "editor.h"

#define MAX_TEXT_SIZE 1024 * 1024 // 1 MB

static char *textBuffer = NULL;
static size_t cursorPos = 0;

void initializeEditor() {
    textBuffer = (char *)malloc(MAX_TEXT_SIZE);
    if (textBuffer == NULL) {
        fprintf(stderr, "Failed to allocate memory for text buffer.\n");
        exit(EXIT_FAILURE);
    }
    textBuffer[0] = '\0'; // Initialize buffer as empty
}

void loadText(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (file) {
        fread(textBuffer, sizeof(char), MAX_TEXT_SIZE - 1, file);
        textBuffer[MAX_TEXT_SIZE - 1] = '\0'; // Ensure null-termination
        fclose(file);
    } else {
        fprintf(stderr, "Could not open file: %s\n", filename);
    }
}

void saveText(const char *filename) {
    FILE *file = fopen(filename, "w");
    if (file) {
        fwrite(textBuffer, sizeof(char), strlen(textBuffer), file);
        fclose(file);
    } else {
        fprintf(stderr, "Could not save to file: %s\n", filename);
    }
}

void editText(const char *newText) {
    strncpy(textBuffer, newText, MAX_TEXT_SIZE - 1);
    textBuffer[MAX_TEXT_SIZE - 1] = '\0'; // Ensure null-termination
}

void cleanupEditor() {
    free(textBuffer);
}

size_t getCursorPos() { return cursorPos; }
void setCursorPos(size_t pos) { if (pos < strlen(textBuffer)) cursorPos = pos; }

void insertText(const char *text) {
    size_t len = strlen(text);
    size_t bufLen = strlen(textBuffer);
    if (bufLen + len >= MAX_TEXT_SIZE) return;
    memmove(textBuffer + cursorPos + len, textBuffer + cursorPos, bufLen - cursorPos + 1);
    memcpy(textBuffer + cursorPos, text, len);
    cursorPos += len;
}

void deleteText(size_t length) {
    size_t bufLen = strlen(textBuffer);
    if (cursorPos + length > bufLen) length = bufLen - cursorPos;
    memmove(textBuffer + cursorPos, textBuffer + cursorPos + length, bufLen - cursorPos - length + 1);
}