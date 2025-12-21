#include <stdio.h>
#include <stdlib.h>
#include <mui/MUI.h>
#include "editor.h"
#include "toolbar.h"
#include "statusline.h"
#include "arexx.h"
#include "mui_helpers.h"

int main(int argc, char *argv[]) {
    struct Library *MUIMasterBase;
    Object *app, *window;

    // Initialize MUI
    if (!(MUIMasterBase = OpenLibrary("muimaster.library", 0))) {
        fprintf(stderr, "Failed to open MUI library.\n");
        return EXIT_FAILURE;
    }

    // Create the application object
    app = ApplicationObject,
        MUIA_Application_Title, "AmiWriter",
        MUIA_Application_Version, "1.0",
        MUIA_Application_Author, "Your Name",
        MUIA_Application_Description, "A modular text editor",
        MUIA_Application_UsedClasses, "MUI",
        SubWindow, window = WindowObject,
            MUIA_Window_Title, "AmiWriter",
            MUIA_Window_ID, 'MAIN',
            MUIA_Window_Open, TRUE,
            TAG_DONE,
        TAG_DONE;

    if (!app) {
        fprintf(stderr, "Failed to create application object.\n");
        CloseLibrary(MUIMasterBase);
        return EXIT_FAILURE;
    }

    // Initialize components
    init_editor();
    init_toolbar();
    init_statusline();
    init_arexx();

    // Main event loop
    DoMethod(app, MUIM_Application_NewInput, NULL);

    // Cleanup
    MUI_DisposeObject(app);
    CloseLibrary(MUIMasterBase);
    return EXIT_SUCCESS;
}