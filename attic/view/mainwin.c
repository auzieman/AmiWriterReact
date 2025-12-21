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
#include <proto/window.h>
#include <proto/utility.h>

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

/* Menu item IDs */
#define MID_OPEN   FULLMENUNUM(MENU_PROJECT, 0, 0)
#define MID_SAVE   FULLMENUNUM(MENU_PROJECT, 1, 0)
#define MID_QUIT   FULLMENUNUM(MENU_PROJECT, 2, 0)
#define MID_COPY   FULLMENUNUM(MENU_EDIT,    0, 0)
#define MID_PASTE  FULLMENUNUM(MENU_EDIT,    1, 0)
#define MID_UNDO   FULLMENUNUM(MENU_EDIT,    2, 0)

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
static struct Gadget *gadgets[GID_LAST];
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
    /* Update the gadget */
    IIntuition->SetGadgetAttrs(
        gadgets[GID_EDITOR],
        windows[WID_MAIN],
        NULL,
        STRINGA_TextVal, (ULONG)editor_buffer,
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
        gadgets[GID_STATUS],
        windows[WID_MAIN],
        NULL,
        STRINGA_TextVal, (ULONG)status_buffer,
        TAG_END);
}

/*
 * Internal: Copy the entire document text to the clipboard buffer.
 */
static VOID CopyDocument(void)
{
    if (!currentDoc) return;
    size_t len = strlen(currentDoc->text);
    if (len >= DOC_MAX_CHARS) len = DOC_MAX_CHARS - 1;
    memcpy(clipboard_buffer, currentDoc->text, len);
    clipboard_buffer[len] = '\0';
    ViewUpdateStatus("Copied document");
}

/*
 * Internal: Paste the clipboard contents at the end of the document and
 * refresh the editor.  Saves the current document text into the undo
 * buffer before modifying.
 */
static VOID PasteClipboard(void)
{
    if (!currentDoc) return;
    /* Save current text for undo */
    size_t oldLen = strlen(currentDoc->text);
    if (oldLen >= DOC_MAX_CHARS) oldLen = DOC_MAX_CHARS - 1;
    memcpy(undo_buffer, currentDoc->text, oldLen);
    undo_buffer[oldLen] = '\0';
    /* Append clipboard text if there is room */
    size_t clipLen = strlen(clipboard_buffer);
    if (oldLen + clipLen >= DOC_MAX_CHARS)
    {
        clipLen = DOC_MAX_CHARS - oldLen - 1;
    }
    memcpy(currentDoc->text + oldLen, clipboard_buffer, clipLen);
    currentDoc->text[oldLen + clipLen] = '\0';
    currentDoc->length = strlen(currentDoc->text);
    currentDoc->dirty = TRUE;
    /* Update editor gadget */
    RefreshEditor();
    ViewUpdateStatus("Pasted clipboard");
}

/*
 * Internal: Undo the last paste operation by restoring from the undo buffer.
 */
static VOID UndoDocument(void)
{
    if (!currentDoc) return;
    size_t len = strlen(undo_buffer);
    if (len >= DOC_MAX_CHARS) len = DOC_MAX_CHARS - 1;
    memcpy(currentDoc->text, undo_buffer, len);
    currentDoc->text[len] = '\0';
    currentDoc->length = strlen(currentDoc->text);
    currentDoc->dirty = TRUE;
    RefreshEditor();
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
     * pointer passed via ASLFR_Window.  Because newer SDK headers
     * sometimes hide the rf_File and rf_Dir members of struct
     * FileRequester, we cast the pointer to our partial structure
     * (defined above) to access these fields【26861606732405†L16-L33】.
     * Note: we avoid non‑standard functions like strlcpy/strlcat here
     * because they may not exist in the OS4 C library.  Instead we
     * use strncpy/strncat to assemble the path safely.
     */
    BOOL result = FALSE;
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
                TAG_DONE);
            if (fr)
            {
                if (IAsl->AslRequest(fr, NULL))
                {
                    struct _FRPartial *partial = (struct _FRPartial *)fr;
                    if (partial->rf_File && partial->rf_Dir)
                    {
                        /* Copy directory into buffer */
                        strncpy(buf, (CONST_STRPTR)partial->rf_Dir, buflen - 1);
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
                            strncat(buf, (CONST_STRPTR)partial->rf_File, remain);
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

    /* Create window object using Reaction macros */
    objects[OID_MAIN] = WindowObject,
        WA_Title,          (ULONG)"AmiWriterMacro",
        WA_Activate,       TRUE,
        WA_DepthGadget,    TRUE,
        WA_DragBar,        TRUE,
        WA_CloseGadget,    TRUE,
        WA_SizeGadget,     TRUE,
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
            /* Editor gadget: multi‑line string */
            LAYOUT_AddChild, gadgets[GID_EDITOR] = StringObject,
                GA_ID,                GID_EDITOR,
                GA_RelVerify,         TRUE,
                GA_TabCycle,          TRUE,
                STRINGA_MaxChars,     DOC_MAX_CHARS - 1,
                STRINGA_Buffer,       (ULONG)editor_buffer,
                STRINGA_WorkBuffer,   (ULONG)editor_work,
                STRINGA_UndoBuffer,   (ULONG)editor_undo,
                STRINGA_TextVal,      (ULONG)editor_buffer,
            StringEnd,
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
        IExec->DeleteMsgPort(AppPort);
        AppPort = NULL;
    }
    windows[WID_MAIN] = NULL;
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
    appSig = (1L << AppPort->mp_SigBit);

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
                        ULONG menuID = (result & WMHI_MENUMASK);
                        switch (menuID)
                        {
                            case MID_OPEN:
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
                            case MID_SAVE:
                            {
                                char path[1024];
                                if (GetFilePath("Save file", TRUE, path, sizeof(path)))
                                {
                                    /* Copy current editor buffer into document and save */
                                    DocSetText(currentDoc, editor_buffer);
                                    if (DocSaveToFile(currentDoc, path))
                                    {
                                        ViewUpdateStatus("Saved file");
                                    }
                                    else
                                    {
                                        ViewUpdateStatus("Failed to save file");
                                    }
                                }
                                else
                                {
                                    ViewUpdateStatus("Save cancelled");
                                }
                                break;
                            }
                            case MID_QUIT:
                                done = TRUE;
                                break;
                            case MID_COPY:
                                CopyDocument();
                                break;
                            case MID_PASTE:
                                PasteClipboard();
                                break;
                            case MID_UNDO:
                                UndoDocument();
                                break;
                            default:
                                break;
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
    if (!(AppPort = IExec->CreateMsgPort()))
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
    ILayout->ActivateLayoutGadget(gadgets[GID_MAIN], windows[WID_MAIN], NULL, (ULONG)gadgets[GID_EDITOR]);

    /* Set initial status */
    ViewUpdateStatus("Ready.");
    /* Run the loop */
    EventLoop();
    /* Clean up */
    DisposeObjects();
    return TRUE;
}
