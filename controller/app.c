#include "app.h"
#include "../model/document.h"
#include "../view/mainwin.h"

/*
 * AppRun: initialise the model, set a greeting, launch the view.
 */
BOOL AppRun(VOID)
{
    struct Document doc;
    DocInit(&doc);
    DocSetText(&doc, "Welcome to AmiWriterMacro!\n\nThis is a simple example based on ReAction macros.");
    /* Launch the window. */
    return MainWin_OpenAndRun(&doc);
}
