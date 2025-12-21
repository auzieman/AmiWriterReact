#include <stdio.h>
#include <stdlib.h>
#include <mui/MUI.h>
#include "toolbar.h"
#include "editor.h"

static struct MUI_CustomClass *toolbarClass;

static void CreateToolbar(Object *app, Object *window) {
    Object *toolbar = ToolbarObject,
        MUIA_Toolbar_Description, (struct MUIP_Toolbar_Description[]) {
            { TDT_BUTTON, 'c', 0, NULL, "Cut", 0 },
            { TDT_BUTTON, 'x', 0, NULL, "Copy", 0 },
            { TDT_BUTTON, 'v', 0, NULL, "Paste", 0 },
            { TDT_BUTTON, 's', 0, NULL, "Save", 0 },
            { TDT_END, 0, 0, NULL, NULL, 0 }
        },
        End;

    DoMethod(toolbar, MUIM_Notify, MUIA_Toolbar_ButtonPressed, MUIV_EveryTime, app, 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    DoMethod(toolbar, MUIM_Notify, MUIA_Toolbar_ButtonPressed, MUIV_EveryTime, window, 2, MUIM_TextEditor_ARexxCmd, "CUT");
    DoMethod(toolbar, MUIM_Notify, MUIA_Toolbar_ButtonPressed, MUIV_EveryTime, window, 2, MUIM_TextEditor_ARexxCmd, "COPY");
    DoMethod(toolbar, MUIM_Notify, MUIA_Toolbar_ButtonPressed, MUIV_EveryTime, window, 2, MUIM_TextEditor_ARexxCmd, "PASTE");
    DoMethod(toolbar, MUIM_Notify, MUIA_Toolbar_ButtonPressed, MUIV_EveryTime, window, 2, MUIM_TextEditor_ARexxCmd, "SAVE");

    SetAttrs(window, MUIA_Window_Contents, toolbar, TAG_DONE);
}

void InitializeToolbar(Object *app, Object *window) {
    CreateToolbar(app, window);
}

void CleanupToolbar() {
    // Cleanup code for the toolbar if necessary
}