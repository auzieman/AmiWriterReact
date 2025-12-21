#ifndef MAINWIN_H
#define MAINWIN_H

#include <exec/types.h>
#include <intuition/intuition.h>

struct Document;

/*
 * Opens the main window, displays the document contents and handles
 * events until the window is closed.  Returns TRUE on clean exit.
 */
BOOL MainWin_OpenAndRun(struct Document *doc);

/*
 * Update the status line with the provided message.  Safe to call
 * after the window is open.  The message will be truncated to the
 * maximum status buffer length.
 */
VOID ViewUpdateStatus(CONST_STRPTR msg);

#endif /* MAINWIN_H */
