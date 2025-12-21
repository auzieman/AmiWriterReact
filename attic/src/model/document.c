// Pure ANSI-C model implementation (no AmigaOS headers)
#include "document.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

AW_Document *aw_document_new(void)
{
    AW_Document *doc = (AW_Document *)malloc(sizeof(AW_Document));
    if (!doc) return NULL;
    doc->text = NULL;
    doc->length = 0;
    return doc;
}

void aw_document_free(AW_Document *doc)
{
    if (!doc) return;
    free(doc->text);
    free(doc);
}

static int aw_document_set_internal(AW_Document *doc, const char *buf, size_t len)
{
    char *copy = (char *)malloc(len + 1);
    if (!copy) return -1;
    memcpy(copy, buf, len);
    copy[len] = '\0';
    free(doc->text);
    doc->text = copy;
    doc->length = len;
    return 0;
}

int aw_document_set_text(AW_Document *doc, const char *text)
{
    if (!doc) return -1;
    if (!text) text = "";
    return aw_document_set_internal(doc, text, strlen(text));
}

const char *aw_document_get_text(const AW_Document *doc)
{
    if (!doc) return "";
    return doc->text ? doc->text : "";
}

int aw_document_load(AW_Document *doc, const char *path)
{
    if (!doc || !path) return -1;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return -1; }
    long sz = ftell(f);
    if (sz < 0) { fclose(f); return -1; }
    rewind(f);
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return -1; }
    size_t n = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    buf[n] = '\0';
    int r = aw_document_set_internal(doc, buf, n);
    free(buf);
    return r;
}

int aw_document_save(const AW_Document *doc, const char *path)
{
    if (!doc || !path) return -1;
    const char *txt = aw_document_get_text(doc);
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    size_t n = fwrite(txt, 1, strlen(txt), f);
    fclose(f);
    return (n == strlen(txt)) ? 0 : -1;
}