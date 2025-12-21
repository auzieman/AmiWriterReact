#define ALL_REACTION_CLASSES
#include <reaction/reaction.h>
#include <reaction/reaction_macros.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/icon.h>
#include <proto/utility.h>

#include <stdio.h>
#include <string.h>

#include "include/view_main.h"
#include "document.h"

/* Simple controller: Manages a single document and the main view.
 * For file open/save we use fixed filename "document.txt" in current directory.
 */

static const char *DEFAULT_DOC = "document.txt";

int AppRun(void)
{
    struct AW_View view;
    struct AW_Document *doc = NULL;
    struct MsgPort *appport = NULL;
    ULONG win_sigmask = 0;
    BOOL running = TRUE;

    if (!aw_view_create(&view)) {
        printf("Failed to create view objects\n");
        return 1;
    }

    if (!aw_view_open_window(&view)) {
        printf("Failed to open window\n");
        aw_view_destroy(&view);
        return 1;
    }

    /* Create a small shared app message port (enables iconification, etc) */
    appport = IExec->CreateMsgPort();
    if (appport) {
        IIntuition->SetAttrs(view.window_obj, WINDOW_AppPort, (ULONG)appport, TAG_DONE);
    }

    /* Create document model */
    doc = aw_document_new();
    if (!doc) {
        aw_view_set_status(&view, "Out of memory");
    } else {
        aw_view_set_status(&view, "Ready");
    }

    /* Cache window signal mask for Wait() */
    IIntuition->GetAttr(WINDOW_SigMask, view.window_obj, (ULONG *)&win_sigmask);

    while (running) {
        ULONG sig = IExec->Wait(win_sigmask | (appport ? (1L << appport->mp_SigBit) : 0) | SIGBREAKF_CTRL_C);
        if (sig & SIGBREAKF_CTRL_C) {
            running = FALSE;
            break;
        }

        if (sig & win_sigmask) {
            WORD code;
            ULONG result;
            while ((result = RA_HandleInput(view.window_obj, &code)) != WMHI_LASTMSG) {
                switch (result & WMHI_CLASSMASK) {
                    case WMHI_GADGETUP:
                    {
                        ULONG gid = result & WMHI_GADGETMASK;
                        if (gid == AW_GID_OPEN) {
                            aw_view_set_status(&view, "Opening...");
                            /* attempt load */
                            if (aw_document_load(doc, DEFAULT_DOC) == 0) {
                                aw_view_set_text(&view, aw_document_get_text(doc));
                                aw_view_set_status(&view, "Loaded document.txt");
                            } else {
                                aw_view_set_status(&view, "Failed to load document.txt");
                            }
                        } else if (gid == AW_GID_SAVE) {
                            aw_view_set_status(&view, "Saving...");
                            /* get text from gadget and save to doc */
                            const char *txt = aw_view_get_text(&view);
                            if (!txt) txt = "";
                            aw_document_set_text(doc, txt);
                            if (aw_document_save(doc, DEFAULT_DOC) == 0) {
                                aw_view_set_status(&view, "Saved document.txt");
                            } else {
                                aw_view_set_status(&view, "Failed to save document.txt");
                            }
                        }
                        break;
                    }
                    case WMHI_CLOSEWINDOW:
                        running = FALSE;
                        break;
                    default:
                        break;
                }
            }
        }

        /* handle appport messages (iconify/uniconify) - simple handling */
        if (appport && (sig & (1L << appport->mp_SigBit))) {
            struct Message *msg;
            while ((msg = GetMsg(appport))) {
                /* ReAction / windowclass takes care of icon messages mostly */
                ReplyMsg(msg);
            }
        }
    }

    /* cleanup */
    if (doc) aw_document_free(doc);
    aw_view_destroy(&view);
    if (appport) IExec->DeleteMsgPort(appport);

    return 0;
}