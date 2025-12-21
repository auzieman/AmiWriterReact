// Pure ANSI-C model (no AmigaOS headers)
#ifndef AW_DOCUMENT_H
#define AW_DOCUMENT_H

#include <stddef.h>

typedef struct AW_Document {
    char *text;        /* NUL terminated text buffer (owned by document) */
    size_t length;     /* length of text (bytes, excluding NUL) */
} AW_Document;

/* Allocate empty document */
AW_Document *aw_document_new(void);

/* Free document and owned memory */
void aw_document_free(AW_Document *doc);

/* Load file into document; returns 0 on success, -1 on error */
int aw_document_load(AW_Document *doc, const char *path);

/* Save document to file; returns 0 on success, -1 on error */
int aw_document_save(const AW_Document *doc, const char *path);

/* Replace document contents (document will copy string) */
int aw_document_set_text(AW_Document *doc, const char *text);

/* Get pointer to internal text (read-only) */
const char *aw_document_get_text(const AW_Document *doc);

#endif /* AW_DOCUMENT_H */