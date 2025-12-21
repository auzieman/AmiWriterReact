#ifndef AW_VIEW_MAIN_H
#define AW_VIEW_MAIN_H

#include <reaction/reaction.h>  /* Object type */
#include <intuition/intuition.h> /* struct Window */
#include <proto/intuition.h>     /* IIntuition etc */

/* Gadget IDs exposed to controller */
enum {
    AW_GID_OPEN = 1,
    AW_GID_SAVE,
    AW_GID_TEXT,
    AW_GID_STATUS
};

/* A small view handle to keep pointers to objects */
struct AW_View {
    Object *app_group;      /* top-level reaction object (unused placeholder) */
    Object *window_obj;     /* Window object */
    struct Window *win;     /* opened Intuition window pointer (RA_OpenWindow result) */
    Object *open_btn;
    Object *save_btn;
    Object *text_gadget;    /* String gadget used as editor for now */
    Object *status_label;
};

/* Create the main window and gadgets; returns non-zero on success.
 * Caller must call aw_view_open_window to actually open and start the RA window.
 */
int aw_view_create(struct AW_View *v);

/* Open the window (RA_OpenWindow) and populate v->win. Returns non-zero on success. */
int aw_view_open_window(struct AW_View *v);

/* Close and dispose the created window and objects */
void aw_view_destroy(struct AW_View *v);

/* Convenience to set the status text (copies into reaction gadget) */
void aw_view_set_status(struct AW_View *v, const char *text);

/* Set the text area contents (safe to call when window is open) */
void aw_view_set_text(struct AW_View *v, const char *text);

/* Get the text area contents (returns pointer owned by gadget; do not free) */
const char *aw_view_get_text(struct AW_View *v);

#endif /* AW_VIEW_MAIN_H */