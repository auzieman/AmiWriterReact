#include "mainwin.h"
#include "../model/document.h"

#include <stdio.h>
#include <string.h>

#define ALL_REACTION_CLASSES
#include <reaction/reaction.h>
#include <reaction/reaction_macros.h>

#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/layout.h>
#include <proto/button.h>
#include <proto/string.h>
#include <gadgets/texteditor.h>
#include <proto/texteditor.h>
#include <proto/window.h>
#include <proto/utility.h>
#include <ctype.h>
#include <exec/ports.h>
#include <intuition/classusr.h>

/* GadTools and ASL support for menus and file requesters */
#include <libraries/gadtools.h>
#include <proto/gadtools.h>
#include <libraries/asl.h>
#include <proto/asl.h>
#include <proto/dos.h>

/*
 * Gadget IDs and indexing.  Keep in sync with objects array usage.
 */
enum
{
    GID_MAIN = 0,    /* parent VGroupObject */
    GID_TOOLBAR,      /* horizontal group for toolbar buttons */
    GID_COPY,         /* Copy button */
    GID_PASTE,        /* Paste button */
    GID_UNDO,         /* Undo button */
    GID_EDITOR,       /* text editor string */
    GID_STATUS,       /* status line string */
    GID_LAST
};

/* Window and object indices */
enum
{
    WID_MAIN = 0,
    WID_LAST
};

enum
{
    OID_MAIN = 0,
    OID_LAST
};

/*
 * Status line buffer length.  Keep this small so the string gadget does not
 * require huge work/undo buffers.  Status messages longer than this will
 * be truncated.
 */
#define STATUS_MAX_CHARS 256

/* Static buffers for the editor and status string gadgets.  The editor
 * buffers are sized to the document model’s DOC_MAX_CHARS, while the
 * status buffers are much smaller.  Each string gadget needs its own
 * Buffer, WorkBuffer and UndoBuffer when STRINGA_MaxChars is large
 *【512521996740959†L1702-L1708】.
 */
static char editor_buffer[DOC_MAX_CHARS];
static char editor_work[DOC_MAX_CHARS];
static char editor_undo[DOC_MAX_CHARS];

/*
 * Pointers for texteditor.gadget.  We open the gadget class manually because
 * it is not auto‑opened by -lraauto.  TextEdBase holds the library base and
 * TextEdClass is the class pointer returned by OpenClass().  These are
 * initialised in BuildObjects() and released in DisposeObjects().
 */
static struct Library *TextEdBase = NULL;
static Class *TextEdClass = NULL;
static struct Interface *ITextEd = NULL;
static struct ClassLibrary *TextEdClassLib = NULL;

static char status_buffer[STATUS_MAX_CHARS];
static char status_work[STATUS_MAX_CHARS];
static char status_undo[STATUS_MAX_CHARS];

/* Clipboard and undo storage for copy/paste/undo operations */
static char clipboard_buffer[DOC_MAX_CHARS];
static char undo_buffer[DOC_MAX_CHARS];

/*
 * Menu definitions.
 * We define menu IDs using the FULLMENUNUM() macro from intuition.h.
 * The menu structure below uses GadTools format and will be attached
 * to the window via the WINDOW_NewMenu tag.  The window class will
 * handle creating and freeing the actual menu strip.
 */

/* Top‑level menu indices */
#define MENU_PROJECT   0
#define MENU_EDIT      1

/* Menu item indices */
#define ITEM_OPEN   0
#define ITEM_SAVE   1
#define ITEM_QUIT   2
#define ITEM_COPY   0
#define ITEM_PASTE  1
#define ITEM_UNDO   2

/* GadTools NewMenu array */
static struct NewMenu menuBar[] = {
    { NM_TITLE, (STRPTR)"Project", 0, 0, 0, 0 },
    { NM_ITEM,  (STRPTR)"Open...", 0, 0, 0, 0 },
    { NM_ITEM,  (STRPTR)"Save...", 0, 0, 0, 0 },
    { NM_ITEM,  (STRPTR)"Quit",    0, 0, 0, 0 },
    { NM_TITLE, (STRPTR)"Edit",    0, 0, 0, 0 },
    { NM_ITEM,  (STRPTR)"Copy",    0, 0, 0, 0 },
    { NM_ITEM,  (STRPTR)"Paste",   0, 0, 0, 0 },
    { NM_ITEM,  (STRPTR)"Undo",    0, 0, 0, 0 },
    { NM_END,   NULL,               0, 0, 0, 0 }
};

/* Local state */
static struct MsgPort *AppPort;
static struct Window *windows[WID_LAST];
static Object *gadgets[GID_LAST];
static Object *objects[OID_LAST];
static struct Document *currentDoc;

/*
 * Refresh the editor gadget with the current document text.  Copies
 * the document’s text into the editor buffer, resets the work/undo
 * buffers, and updates the gadget’s STRINGA_TextVal.  This should be
 * called after loading a file or when the document contents change.
 */
static VOID RefreshEditor(void)
{
    if (!currentDoc || !gadgets[GID_EDITOR] || !windows[WID_MAIN])
        return;
    /* Copy document text into editor buffer (truncate if necessary) */
    size_t len = strlen(currentDoc->text);
    if (len >= DOC_MAX_CHARS) len = DOC_MAX_CHARS - 1;
    memcpy(editor_buffer, currentDoc->text, len);
    editor_buffer[len] = '\0';
    /* Reset work and undo buffers */
    editor_work[0] = '\0';
    editor_undo[0] = '\0';
    /* Update the texteditor gadget with the new contents. */
    IIntuition->SetGadgetAttrs(
        (struct Gadget *)gadgets[GID_EDITOR],
        windows[WID_MAIN],
        NULL,
        GA_TEXTEDITOR_Contents, (ULONG)editor_buffer,
        TAG_END);
}

/*
 * Update the status line text.  Copies the message into the status
 * buffer, truncating if necessary, and sets the gadget’s text.
 */
VOID ViewUpdateStatus(CONST_STRPTR msg)
{
    if (!windows[WID_MAIN] || !gadgets[GID_STATUS])
        return;

    /* Copy message into status buffer (truncate) */
    if (!msg) msg = "";
    size_t len = strlen(msg);
    if (len >= STATUS_MAX_CHARS) len = STATUS_MAX_CHARS - 1;
    memcpy(status_buffer, msg, len);
    status_buffer[len] = '\0';
    status_work[0] = '\0';
    status_undo[0] = '\0';

    /* Update the read‑only string gadget */
    IIntuition->SetGadgetAttrs(
        (struct Gadget *)gadgets[GID_STATUS],
        windows[WID_MAIN],
        NULL,
        STRINGA_TextVal, (ULONG)status_buffer,
        TAG_END);
}

/*
 * Synchronise the document model with the current editor contents.
 * Reads GA_TEXTEDITOR_Contents and copies it into the document buffer.
 */
static BOOL SyncDocumentFromEditor(void)
{
    if (!currentDoc || !gadgets[GID_EDITOR])
        return FALSE;
    struct GP_TEXTEDITOR_ExportText msg;
    msg.MethodID = GM_TEXTEDITOR_ExportText;
    msg.GInfo    = NULL;
    STRPTR contents = (STRPTR)IIntuition->IDoMethodA(gadgets[GID_EDITOR], (Msg)&msg);
    if (!contents)
        return FALSE;
    DocSetText(currentDoc, contents);
    IExec->FreeVec(contents);
    return TRUE;
}

/* Case-insensitive extension check, expects ext like ".rtf". */
static BOOL PathHasExt(const char *path, const char *ext)
{
    if (!path || !ext) return FALSE;
    const char *dot = strrchr(path, '.');
    if (!dot) return FALSE;
    while (*dot && *ext)
    {
        if (tolower((int)*dot) != tolower((int)*ext))
            return FALSE;
        ++dot;
        ++ext;
    }
    return (*dot == '\0' && *ext == '\0');
}

/*
 * Internal: Copy the entire document text to the clipboard buffer.
 */
static VOID CopyDocument(void)
{
    if (!currentDoc || !gadgets[GID_EDITOR]) return;

    /* Export selection if present, otherwise export all text */
    BOOL hasSel = FALSE;
    IIntuition->GetAttrs(
        gadgets[GID_EDITOR],
        GA_TEXTEDITOR_AreaMarked, (ULONG *)&hasSel,
        TAG_END);

    STRPTR exported = NULL;
    if (hasSel)
    {
        struct GP_TEXTEDITOR_ExportText msg = { GM_TEXTEDITOR_ExportBlock, NULL };
        exported = (STRPTR)IIntuition->IDoMethodA(gadgets[GID_EDITOR], (Msg)&msg);
    }
    else
    {
        struct GP_TEXTEDITOR_ExportText msg = { GM_TEXTEDITOR_ExportText, NULL };
        exported = (STRPTR)IIntuition->IDoMethodA(gadgets[GID_EDITOR], (Msg)&msg);
    }

    if (!exported)
    {
        ViewUpdateStatus("Copy failed");
        return;
    }

    /* Cache in our local clipboard buffer (for undo/paste fallback) */
    size_t len = strlen(exported);
    /* Trim trailing CR/LF so pastes do not force a new line */
    while (len > 0 && (exported[len-1] == '\n' || exported[len-1] == '\r'))
    {
        len--;
    }
    if (len >= DOC_MAX_CHARS) len = DOC_MAX_CHARS - 1;
    memcpy(clipboard_buffer, exported, len);
    clipboard_buffer[len] = '\0';

    IExec->FreeVec(exported);
    ViewUpdateStatus(hasSel ? "Copied selection" : "Copied document");
}

/*
 * Internal: Paste the clipboard contents at the end of the document and
 * refresh the editor.  Saves the current document text into the undo
 * buffer before modifying.
 */
static VOID PasteClipboard(void)
{
    if (!currentDoc) return;
    /* Ensure document matches editor before modifying. */
    SyncDocumentFromEditor();
    /* Save current text for undo */
    size_t oldLen = strlen(currentDoc->text);
    if (oldLen >= DOC_MAX_CHARS) oldLen = DOC_MAX_CHARS - 1;
    memcpy(undo_buffer, currentDoc->text, oldLen);
    undo_buffer[oldLen] = '\0';
    CONST_STRPTR src = clipboard_buffer;

    if (!src || src[0] == '\0')
    {
        ViewUpdateStatus("Clipboard empty");
        return;
    }

    /* Insert clipboard into gadget at cursor position */
    struct GP_TEXTEDITOR_InsertText msg;
    msg.MethodID = GM_TEXTEDITOR_InsertText;
    msg.GInfo    = NULL;
    msg.text     = (STRPTR)src;
    msg.pos      = GV_TEXTEDITOR_InsertText_Cursor;
    IIntuition->IDoMethodA(gadgets[GID_EDITOR], (Msg)&msg);
    SyncDocumentFromEditor();
    /* Force a refresh so the paste shows immediately */
    RefreshEditor();
    ILayout->ActivateLayoutGadget((struct Gadget *)gadgets[GID_MAIN], windows[WID_MAIN], NULL, GID_EDITOR);
    ViewUpdateStatus("Pasted clipboard");
}

/*
 * Internal: Undo the last paste operation by restoring from the undo buffer.
 */
static VOID UndoDocument(void)
{
    if (!currentDoc) return;
    /* Sync before undo so length/dirty flags stay accurate */
    SyncDocumentFromEditor();
    IIntuition->SetGadgetAttrs(
        (struct Gadget *)gadgets[GID_EDITOR],
        windows[WID_MAIN],
        NULL,
        GA_TEXTEDITOR_Contents, (ULONG)undo_buffer,
        TAG_END);
    SyncDocumentFromEditor();
    ILayout->ActivateLayoutGadget((struct Gadget *)gadgets[GID_MAIN], windows[WID_MAIN], NULL, GID_EDITOR);
    ViewUpdateStatus("Undo");
}

/*
 * Internal helper to present an ASL file requester.  If saveMode is TRUE,
 * the requester will be in save mode.  On success, the selected path is
 * copied into the supplied buffer (buf) and TRUE is returned.  On
 * failure or cancel, FALSE is returned and buf is untouched.
 */
/*
 * Helper structure mirroring the beginning of struct FileRequester.
 * According to the AmigaOS 4 ASL documentation, the FileRequester
 * begins with a reserved pointer followed by pointers to the
 * selected file name and directory name (rf_File and rf_Dir)【26861606732405†L16-L33】.
 * On some SDK versions the struct definition is not available or
 * the rf_File/rf_Dir members are hidden by macros, which causes
 * compilation errors when dereferencing them.  To avoid such
 * compile‑time issues without breaking the ABI, we cast the
 * requester pointer to this dummy structure and read the first
 * three pointer fields.  This preserves the intended behaviour on
 * systems where the rf_File and rf_Dir fields exist, while still
 * compiling on SDKs where they are not visible.
 */
struct _FRPartial {
    APTR   rf_Reserved1;
    char  *rf_File;
    char  *rf_Dir;
};

static BOOL GetFilePath(CONST_STRPTR title, BOOL saveMode, STRPTR buf, ULONG buflen)
{
    /*
     * Display an ASL requester to select a file for open or save.  The
     * standard AmigaOS 4 file requester expects the current window
     * pointer passed via ASLFR_Window.  We use the public fr_File /
     * fr_Drawer members directly.  Keep the tag list minimal for
     * maximum compatibility.
     * Note: we avoid non-standard functions like strlcpy/strlcat here
     * because they may not exist in the OS4 C library.  Instead we
     * use strncpy/strncat to assemble the path safely.
     */
    BOOL result = FALSE;
    if (!windows[WID_MAIN])
    {
        return FALSE;
    }
    struct Library *AslBase = IExec->OpenLibrary("asl.library", 50);
    if (AslBase)
    {
        struct AslIFace *IAsl = (struct AslIFace *)IExec->GetInterface(AslBase, "main", 1, NULL);
        if (IAsl)
        {
            struct FileRequester *fr = IAsl->AllocAslRequestTags(ASL_FileRequest,
                ASLFR_Window,     (ULONG)windows[WID_MAIN],
                ASLFR_TitleText,  (ULONG)title,
                ASLFR_DoSaveMode, (ULONG)saveMode,
                ASLFR_PrivateIDCMP, TRUE,
                ASLFR_SleepWindow,  TRUE,
                ASLFR_RejectIcons,  TRUE,
                ASLFR_InitialDrawer, (ULONG)"PROGDIR:",
                TAG_DONE);
            if (fr)
            {
                if (IAsl->AslRequest(fr, NULL))
                {
                    if (fr->fr_File && fr->fr_Drawer)
                    {
                        /* Copy directory into buffer */
                        strncpy(buf, (CONST_STRPTR)fr->fr_Drawer, buflen - 1);
                        buf[buflen - 1] = '\0';
                        /* Ensure trailing slash or colon */
                        size_t len = strlen(buf);
                        if (len > 0 && buf[len-1] != '/' && buf[len-1] != ':')
                        {
                            if (len < buflen - 1)
                            {
                                buf[len] = '/';
                                len++;
                                buf[len] = '\0';
                            }
                        }
                        /* Append filename */
                        size_t remain = (buflen > len) ? buflen - len - 1 : 0;
                        if (remain > 0)
                        {
                            strncat(buf, (CONST_STRPTR)fr->fr_File, remain);
                        }
                        result = TRUE;
                    }
                }
                IAsl->FreeAslRequest(fr);
            }
            IExec->DropInterface((struct Interface *)IAsl);
        }
        IExec->CloseLibrary(AslBase);
    }
    return result;
}

/*
 * Handle menu selections. The selection ID comes from the RA_HandleInput
 * "code" parameter (not the WMHI result), and multiple selections may
 * be chained via MenuItem->NextSelect.
 */
static BOOL HandleMenuPick(UWORD selection)
{
    if (!windows[WID_MAIN])
        return FALSE;

    struct Menu *menuStrip = NULL;
    IIntuition->GetAttr(WINDOW_MenuStrip, objects[OID_MAIN], (ULONG *)&menuStrip);
    while (selection != MENUNULL)
    {
        struct MenuItem *item = NULL;
        if (menuStrip)
            item = IIntuition->ItemAddress(menuStrip, selection);

        switch (MENUNUM(selection))
        {
            case MENU_PROJECT:
                switch (ITEMNUM(selection))
                {
                    case ITEM_OPEN:
                    {
                        char path[1024];
                        if (GetFilePath("Open file", FALSE, path, sizeof(path)))
                        {
                            if (DocLoadFromFile(currentDoc, path))
                            {
                                RefreshEditor();
                                ViewUpdateStatus("Loaded file");
                            }
                            else
                            {
                                ViewUpdateStatus("Failed to open file");
                            }
                        }
                        else
                        {
                            ViewUpdateStatus("Open cancelled");
                        }
                        break;
                    }
                    case ITEM_SAVE:
                    {
                        char path[1024];
                        if (GetFilePath("Save file", TRUE, path, sizeof(path)))
                        {
                            SyncDocumentFromEditor();
                            BOOL ok = FALSE;
                            if (PathHasExt(path, ".rtf") || PathHasExt(path, ".doc"))
                            {
                                ok = DocSaveAsRtf(currentDoc, path);
                            }
                            else
                            {
                                ok = DocSaveToFile(currentDoc, path);
                            }
                            ViewUpdateStatus(ok ? "Saved file" : "Failed to save file");
                        }
                        else
                        {
                            ViewUpdateStatus("Save cancelled");
                        }
                        break;
                    }
                    case ITEM_QUIT:
                        return TRUE;
                    default:
                        break;
                }
                break;
            case MENU_EDIT:
                switch (ITEMNUM(selection))
                {
                    case ITEM_COPY:
                        CopyDocument();
                        break;
                    case ITEM_PASTE:
                        PasteClipboard();
                        break;
                    case ITEM_UNDO:
                        UndoDocument();
                        break;
                    default:
                        break;
                }
                break;
            default:
                break;
        }

        if (!item)
        {
            selection = MENUNULL;
        }
        else if (windows[WID_MAIN])
        {
            selection = item->NextSelect;
        }
        else
        {
            selection = MENUNULL;
        }
    }

    return FALSE;
}

/*
 * Build the window object and its gadget hierarchy.  Returns TRUE on
 * success.  Uses Reaction macros to simplify object creation and relies
 * on -lraauto for automatic class opening.
 */
static BOOL BuildObjects(void)
{
    /* Copy the document text into the editor buffer before building */
    if (currentDoc)
    {
        size_t docLen = strlen(currentDoc->text);
        if (docLen >= DOC_MAX_CHARS) docLen = DOC_MAX_CHARS - 1;
        memcpy(editor_buffer, currentDoc->text, docLen);
        editor_buffer[docLen] = '\0';
    }
    else
    {
        editor_buffer[0] = '\0';
    }
    /* Clear work/undo buffers */
    editor_work[0] = '\0';
    editor_undo[0] = '\0';
    status_buffer[0] = '\0';
    status_work[0] = '\0';
    status_undo[0] = '\0';

    /* Ensure texteditor.gadget is open.  We open the class manually because
     * it is not auto‑opened by -lraauto.  If not already open, attempt
     * to open the library and class.  If any step fails, return FALSE.
     */
    if (!TextEdClass)
    {
        /* Open library for interface (some SDKs still expect this) */
        TextEdBase = IExec->OpenLibrary("texteditor.gadget", 0);
        if (!TextEdBase)
        {
            return FALSE;
        }
        ITextEd = (struct Interface *)IExec->GetInterface(TextEdBase, "main", 1, NULL);
        if (!ITextEd)
        {
            IExec->CloseLibrary(TextEdBase);
            TextEdBase = NULL;
            return FALSE;
        }
        /* OS4 OpenClass: returns ClassLibrary*, fills Class* */
        TextEdClassLib = IIntuition->OpenClass("texteditor.gadget", 0, &TextEdClass);
        if (!TextEdClassLib || !TextEdClass)
        {
            IExec->DropInterface(ITextEd);
            ITextEd = NULL;
            IExec->CloseLibrary(TextEdBase);
            TextEdBase = NULL;
            TextEdClassLib = NULL;
            return FALSE;
        }
    }

    /* Create window object using Reaction macros */
    objects[OID_MAIN] = WindowObject,
        WA_Title,          (ULONG)"AmiWriterPath1",
        WA_Activate,       TRUE,
        WA_DepthGadget,    TRUE,
        WA_DragBar,        TRUE,
        WA_CloseGadget,    TRUE,
        WA_SizeGadget,     TRUE,
        WA_NewLookMenus,   TRUE,
        WINDOW_AppPort,    (ULONG)AppPort,
        WINDOW_Position,   WPOS_CENTERSCREEN,
        /* Attach our menu bar */
        WINDOW_NewMenu,    (ULONG)menuBar,
        WINDOW_ParentGroup, gadgets[GID_MAIN] = VGroupObject,
            LAYOUT_SpaceOuter, TRUE,
            LAYOUT_DeferLayout, TRUE,
            /* Toolbar row: horizontal group containing Copy/Paste/Undo buttons */
            LAYOUT_AddChild, gadgets[GID_TOOLBAR] = HGroupObject,
                LAYOUT_SpaceOuter, TRUE,
                LAYOUT_AddChild, gadgets[GID_COPY] = ButtonObject,
                    GA_ID,        GID_COPY,
                    GA_Text,      (ULONG)"Copy",
                    GA_RelVerify, TRUE,
                ButtonEnd,
                LAYOUT_AddChild, gadgets[GID_PASTE] = ButtonObject,
                    GA_ID,        GID_PASTE,
                    GA_Text,      (ULONG)"Paste",
                    GA_RelVerify, TRUE,
                ButtonEnd,
                LAYOUT_AddChild, gadgets[GID_UNDO] = ButtonObject,
                    GA_ID,        GID_UNDO,
                    GA_Text,      (ULONG)"Undo",
                    GA_RelVerify, TRUE,
                ButtonEnd,
            LayoutEnd,
            CHILD_WeightedHeight, 0,
            /* Editor gadget: texteditor.gadget */
            LAYOUT_AddChild, gadgets[GID_EDITOR] = IIntuition->NewObject(TextEdClass, NULL,
                GA_ID,               GID_EDITOR,
                GA_RelVerify,        TRUE,
                GA_TabCycle,         TRUE,
                /* Provide initial content.  GA_TEXTEDITOR_Contents tells the
                 * gadget where to find the initial text.  Note: the gadget
                 * will allocate its own buffer internally, so you should not
                 * free editor_buffer until after the gadget is disposed.
                 */
                GA_TEXTEDITOR_Contents,  (ULONG)editor_buffer,
                TAG_DONE),
            CHILD_WeightedHeight, 100,
            /* Status line gadget: read‑only string */
            LAYOUT_AddChild, gadgets[GID_STATUS] = StringObject,
                GA_ID,               GID_STATUS,
                GA_ReadOnly,         TRUE,
                GA_RelVerify,        FALSE,
                GA_TabCycle,         FALSE,
                STRINGA_MaxChars,    STATUS_MAX_CHARS - 1,
                STRINGA_Buffer,      (ULONG)status_buffer,
                STRINGA_WorkBuffer,  (ULONG)status_work,
                STRINGA_UndoBuffer,  (ULONG)status_undo,
                STRINGA_TextVal,     (ULONG)status_buffer,
            StringEnd,
            CHILD_WeightedHeight, 0,
        EndGroup,
    EndWindow;

    return (objects[OID_MAIN] != NULL);
}

/*
 * Clean up objects and message port.  Disposes the window object
 * (closing the window if open) and deletes the app port.
 */
static VOID DisposeObjects(void)
{
    if (objects[OID_MAIN])
    {
        IIntuition->DisposeObject(objects[OID_MAIN]);
        objects[OID_MAIN] = NULL;
    }
    if (AppPort)
    {
        IExec->FreeSysObject(ASOT_PORT, AppPort);
        AppPort = NULL;
    }
    windows[WID_MAIN] = NULL;

    /* Close texteditor.gadget class and drop its interface */
    if (TextEdClassLib)
    {
        IIntuition->CloseClass(TextEdClassLib);
        TextEdClassLib = NULL;
        TextEdClass = NULL;
    }
    if (ITextEd)
    {
        IExec->DropInterface(ITextEd);
        ITextEd = NULL;
    }
    if (TextEdBase)
    {
        IExec->CloseLibrary(TextEdBase);
        TextEdBase = NULL;
    }
}

/*
 * Main event loop.  Uses the window’s signal mask and RA_HandleInput.
 */
static VOID EventLoop(void)
{
    ULONG sigmask = 0;
    ULONG appSig  = 0;
    ULONG done    = FALSE;

    /* Obtain the window wait signal mask */
    IIntuition->GetAttr(WINDOW_SigMask, objects[OID_MAIN], &sigmask);
    if (AppPort)
    {
        appSig = (1L << AppPort->mp_SigBit);
    }

    while (!done)
    {
        ULONG wait = IExec->Wait(sigmask | SIGBREAKF_CTRL_C | appSig);
        if (wait & SIGBREAKF_CTRL_C)
        {
            done = TRUE;
        }
        else
        {
            ULONG result;
            UWORD code;
            while ((result = RA_HandleInput(objects[OID_MAIN], &code)) != WMHI_LASTMSG)
            {
                switch (result & WMHI_CLASSMASK)
                {
                    case WMHI_CLOSEWINDOW:
                        done = TRUE;
                        break;
                    case WMHI_GADGETUP:
                    {
                        ULONG gid = (result & WMHI_GADGETMASK);
                        switch (gid)
                        {
                            case GID_COPY:
                                CopyDocument();
                                break;
                            case GID_PASTE:
                                PasteClipboard();
                                break;
                            case GID_UNDO:
                                UndoDocument();
                                break;
                            default:
                                break;
                        }
                        break;
                    }
                    case WMHI_MENUPICK:
                    {
                        if (HandleMenuPick(code))
                        {
                            done = TRUE;
                        }
                        break;
                    }
                    case WMHI_ICONIFY:
                        RA_Iconify(objects[OID_MAIN]);
                        windows[WID_MAIN] = NULL;
                        break;
                    case WMHI_UNICONIFY:
                        windows[WID_MAIN] = (struct Window *)RA_OpenWindow(objects[OID_MAIN]);
                        if (windows[WID_MAIN])
                        {
                            IIntuition->GetAttr(WINDOW_SigMask, objects[OID_MAIN], &sigmask);
                        }
                        else
                        {
                            done = TRUE; /* error re‑opening window */
                        }
                        break;
                    default:
                        break;
                }
            }
        }
    }
}

/*
 * Open the window, run the event loop, and dispose objects.  Returns
 * TRUE on success.  The document pointer must remain valid for the
 * lifetime of the window.
 */
BOOL MainWin_OpenAndRun(struct Document *doc)
{
    currentDoc = doc;
    /* Create a message port for app messages / iconify support */
    AppPort = (struct MsgPort *)IExec->AllocSysObjectTags(ASOT_PORT, TAG_DONE);
    if (!AppPort)
    {
        return FALSE;
    }
    /* Build the objects tree */
    if (!BuildObjects())
    {
        DisposeObjects();
        return FALSE;
    }
    /* Open the window */
    windows[WID_MAIN] = (struct Window *)RA_OpenWindow(objects[OID_MAIN]);
    if (!windows[WID_MAIN])
    {
        DisposeObjects();
        return FALSE;
    }
    /* Activate the editor gadget */
    ILayout->ActivateLayoutGadget((struct Gadget *)gadgets[GID_MAIN], windows[WID_MAIN], NULL, GID_EDITOR);

    /* Set initial status */
    ViewUpdateStatus("Ready.");
    /* Run the loop */
    EventLoop();
    /* Clean up */
    DisposeObjects();
    return TRUE;
}
