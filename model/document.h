#ifndef DOCUMENT_H
#define DOCUMENT_H

#include <exec/types.h>

/*
 * Simple document model.  The buffer holds up to DOC_MAX_CHARS-1
 * characters; DocSetText() truncates longer strings.  The model
 * remains pure ANSI C with no AmigaOS dependencies.
 */

#define DOC_MAX_CHARS 4096

struct Document
{
    STRPTR filename;    /* path of current file, or NULL if none */
    BOOL   dirty;       /* TRUE if unsaved changes */
    ULONG  length;      /* number of characters in buffer (bytes, not including NUL) */
    char   text[DOC_MAX_CHARS]; /* NUL‑terminated text buffer */
};

/* Initialise a document to empty. */
VOID DocInit(struct Document *doc);

/* Replace the document contents with src (truncated to DOC_MAX_CHARS-1). */
VOID DocSetText(struct Document *doc, CONST_STRPTR src);

/* Return a pointer to the document text (always NUL‑terminated). */
STRPTR DocGetText(struct Document *doc);

/*
 * Load a text file into the document.  The contents of the file are
 * read into the document buffer (truncated to DOC_MAX_CHARS-1).  The
 * document's filename field is updated to a copy of the supplied
 * filename.  On success the dirty flag is cleared.  Returns TRUE
 * if the file was loaded successfully, or FALSE on error (e.g. file
 * not found).  This function uses standard ANSI C file I/O and does
 * not rely on any AmigaOS specific APIs.
 */
BOOL DocLoadFromFile(struct Document *doc, CONST_STRPTR filename);

/*
 * Save the document contents to a file.  Writes the current text
 * buffer to the specified filename (truncating existing files).  The
 * document's filename field is updated to a copy of the supplied
 * filename and the dirty flag is cleared on success.  Returns TRUE
 * if the file was saved successfully, or FALSE on error (e.g. unable
 * to open file).  This function uses standard ANSI C file I/O.
 */
BOOL DocSaveToFile(struct Document *doc, CONST_STRPTR filename);

/*
 * Save the document as a minimal RTF.  The output is plain text with
 * basic escaping so it can be opened on mainstream platforms.  Returns
 * TRUE on success.
 */
BOOL DocSaveAsRtf(struct Document *doc, CONST_STRPTR filename);

#endif /* DOCUMENT_H */
