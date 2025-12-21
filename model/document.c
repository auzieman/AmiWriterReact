#include "document.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * Initialise a document to empty.  Resets filename, dirty flag,
 * length and clears the text buffer.
 */
VOID DocInit(struct Document *doc)
{
    if (!doc) return;
    doc->filename = NULL;
    doc->dirty    = FALSE;
    doc->length   = 0;
    doc->text[0]  = '\0';
}

/*
 * Replace the document contents.  If src is NULL, the document is
 * cleared.  If src is longer than DOC_MAX_CHARS-1, it is truncated.
 */
VOID DocSetText(struct Document *doc, CONST_STRPTR src)
{
    if (!doc) return;
    if (!src) src = "";
    ULONG len = strlen(src);
    if (len >= DOC_MAX_CHARS) len = DOC_MAX_CHARS - 1;
    memcpy(doc->text, src, len);
    doc->text[len] = '\0';
    doc->length    = len;
    doc->dirty     = TRUE;
}

/*
 * Return a pointer to the NUL‑terminated document buffer.  Ensures
 * NUL termination at the recorded length.
 */
STRPTR DocGetText(struct Document *doc)
{
    if (!doc) return (STRPTR)"";
    if (doc->length >= DOC_MAX_CHARS)
    {
        doc->text[DOC_MAX_CHARS-1] = '\0';
    }
    else
    {
        doc->text[doc->length] = '\0';
    }
    return doc->text;
}

/*
 * Load a text file into the document.  The contents of the file are
 * read into the document buffer (truncated to DOC_MAX_CHARS-1).  The
 * document's filename field is updated to a copy of the supplied
 * filename.  On success the dirty flag is cleared.  Returns TRUE
 * if the file was loaded successfully, or FALSE on error (e.g. file
 * not found).  This function uses standard ANSI C file I/O and does
 * not rely on any AmigaOS specific APIs.
 */
BOOL DocLoadFromFile(struct Document *doc, CONST_STRPTR filename)
{
    if (!doc || !filename) return FALSE;
    FILE *fp = fopen(filename, "r");
    if (!fp)
    {
        return FALSE;
    }
    /* Read up to DOC_MAX_CHARS-1 bytes into the buffer */
    size_t bytesRead = fread(doc->text, 1, DOC_MAX_CHARS - 1, fp);
    /* Null‑terminate */
    doc->text[bytesRead] = '\0';
    doc->length = (ULONG)bytesRead;
    fclose(fp);
    /* Free any existing filename and copy new one */
    if (doc->filename)
    {
        free(doc->filename);
        doc->filename = NULL;
    }
    doc->filename = strdup(filename);
    if (!doc->filename)
    {
        /* allocation failed; mark dirty but keep text */
        doc->dirty = TRUE;
        return TRUE;
    }
    /* Mark as clean */
    doc->dirty = FALSE;
    return TRUE;
}


/*
 * Save the document contents to a file.  Writes the current text
 * buffer to the specified filename (truncating existing files).  The
 * document's filename field is updated to a copy of the supplied
 * filename and the dirty flag is cleared on success.  Returns TRUE
 * if the file was saved successfully, or FALSE on error (e.g. unable
 * to open file).  This function uses standard ANSI C file I/O.
 */
BOOL DocSaveToFile(struct Document *doc, CONST_STRPTR filename)
{
    if (!doc || !filename) return FALSE;
    /* Ensure length matches current buffer contents */
    doc->length = strlen(doc->text);
    FILE *fp = fopen(filename, "w");
    if (!fp)
    {
        return FALSE;
    }
    /* Write the document text */
    size_t bytesWritten = fwrite(doc->text, 1, doc->length, fp);
    fclose(fp);
    if (bytesWritten != doc->length)
    {
        /* failed to write full file */
        return FALSE;
    }
    /* Update filename and clear dirty flag */
    if (doc->filename)
    {
        free(doc->filename);
        doc->filename = NULL;
    }
    doc->filename = strdup(filename);
    if (!doc->filename)
    {
        doc->dirty = FALSE;
        return TRUE;
    }
    doc->dirty = FALSE;
    return TRUE;
}

/*
 * Minimal RTF writer.  Escapes control characters and newlines so the
 * file can be opened in WordPad/Word.  Keeps formatting simple: one
 * font, default size.
 */
BOOL DocSaveAsRtf(struct Document *doc, CONST_STRPTR filename)
{
    if (!doc || !filename) return FALSE;
    doc->length = strlen(doc->text);
    FILE *fp = fopen(filename, "w");
    if (!fp)
    {
        return FALSE;
    }

    /* Header with a single font entry (Courier New) */
    fputs("{\\rtf1\\ansi\\deff0\n", fp);
    fputs("{\\fonttbl{\\f0\\fnil\\fcharset0 Courier New;}}\n", fp);
    fputs("\\viewkind4\\uc1\\pard\\f0\\fs24 ", fp);

    /* Escape content */
    const unsigned char *p = (const unsigned char *)doc->text;
    while (*p)
    {
        unsigned char c = *p++;
        switch (c)
        {
            case '\\':
                fputs("\\\\", fp);
                break;
            case '{':
                fputs("\\{", fp);
                break;
            case '}':
                fputs("\\}", fp);
                break;
            case '\r':
                /* ignore CR, handle on LF */
                break;
            case '\n':
                fputs("\\par\n", fp);
                break;
            default:
                if (c < 0x20 || c > 0x7e)
                {
                    /* Non‑ASCII: emit as unicode escape; fallback '?' */
                    fprintf(fp, "\\u%d?", (short)c);
                }
                else
                {
                    fputc((int)c, fp);
                }
                break;
        }
    }

    fputs("\n}\n", fp);
    fclose(fp);

    if (doc->filename)
    {
        free(doc->filename);
        doc->filename = NULL;
    }
    doc->filename = strdup(filename);
    if (!doc->filename)
    {
        doc->dirty = FALSE;
        return TRUE;
    }
    doc->dirty = FALSE;
    return TRUE;
}
