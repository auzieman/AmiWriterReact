#define ALL_REACTION_CLASSES
#include <reaction/reaction.h>
#include <reaction/reaction_macros.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/icon.h>
#include <proto/utility.h>

#include "include/view_main.h"

/* NOTE:
 * We intentionally keep the view code simple and use a STRING gadget as the editable area.
 * Some STRING gadget attribute names differ between SDK versions. We use generic GA_Text
 * during creation and SetGadgetAttrs to update. This should work on AmigaOS4 with ReAction.
 */

int aw_view_create(struct AW_View *v)
{
    if (!v) return 0;
    v->app_group = NULL;
    v->window_obj = NULL;
    v->win = NULL;
    v->open_btn = v->save_btn = v->text_gadget = v->status_label = NULL;

    /* Build the UI: top toolbar (Open, Save), middle string gadget, bottom status label */
    v->window_obj =
        WindowObject,
            WA_Title, "AmiWriter",
            WA_Left, 50,
            WA_Top, 50,
            WA_SizeGadget, TRUE,
            WA_DepthGadget, TRUE,
            WINDOW_Position, WPOS_CENTERSCREEN,
            WINDOW_IconTitle, "AmiWriter",
            WINDOW_Icon, IIcon->GetDiskObject("PROGDIR:AmiWriter"),
            WINDOW_ParentGroup, VGroupObject,
                Child, HGroupObject,
                    Child, v->open_btn = ButtonObject, GA_ID, AW_GID_OPEN, GA_RelVerify, TRUE, GA_Text, "Open", ButtonEnd,
                    Child, v->save_btn = ButtonObject, GA_ID, AW_GID_SAVE, GA_RelVerify, TRUE, GA_Text, "Save", ButtonEnd,
                EndGroup,
                Child, v->text_gadget = StringObject,
                    GA_ID, AW_GID_TEXT,
                    STRINGA_MaxChars, 32768,
                    STRINGA_TextVal, "", /* initial empty */
                StringEnd,
                Child, v->status_label = TextObject, GA_ID, AW_GID_STATUS, GA_ReadOnly, TRUE, GA_Text, "Ready", TextEnd,
            EndGroup,
        EndWindow;

    return (v->window_obj != NULL);
}

int aw_view_open_window(struct AW_View *v)
{
    if (!v || !v->window_obj) return 0;
    v->win = RA_OpenWindow(v->window_obj);
    return (v->win != NULL);
}

void aw_view_destroy(struct AW_View *v)
{
    if (!v) return;
    if (v->win) {
        IIntuition->CloseWindow(v->win);
        v->win = NULL;
    }
    if (v->window_obj) {
        IIntuition->DisposeObject(v->window_obj);
        v->window_obj = NULL;
    }
    /* note: objects are disposed by DisposeObject */
    v->open_btn = v->save_btn = v->text_gadget = v->status_label = NULL;
}

/* Set status text */
void aw_view_set_status(struct AW_View *v, const char *text)
{
    if (!v || !v->status_label) return;
    /* Update the read-only TextObject with GA_Text */
    IIntuition->SetAttrs(v->status_label, GA_Text, (ULONG)text, TAG_DONE);
}

/* Set text gadget contents. Use STRINGA_TextVal tag which is commonly present in SDK. */
void aw_view_set_text(struct AW_View *v, const char *text)
{
    if (!v || !v->text_gadget) return;
    IIntuition->SetAttrs(v->text_gadget, STRINGA_TextVal, (ULONG)text, TAG_DONE);
}

/* Retrieve text contents. The returned pointer is owned by the gadget internals; copy if needed. */
const char *aw_view_get_text(struct AW_View *v)
{
    if (!v || !v->text_gadget) return NULL;
    const char *buf = NULL;
    IIntuition->GetAttr(STRINGA_TextVal, v->text_gadget, (ULONG *)&buf);
    return buf;
}