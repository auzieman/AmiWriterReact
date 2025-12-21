#include <MUI/MUI.h>
#include <exec/types.h>
#include <exec/memory.h>
#include <libraries/mui.h>
#include <proto/muimaster.h>
#include <proto/exec.h>

Object *CreateButton(const char *label, ULONG id) {
    return ButtonObject,
        MUIA_Button_Label, label,
        MUIA_Button_ID, id,
        End;
}

Object *CreateTextEditor(ULONG *colorMap) {
    return NewObject(MUI_CLASS_TEXTEDITOR, NULL,
        MUIA_TextEditor_ColorMap, colorMap,
        MUIA_TextEditor_Contents, "",
        End);
}

Object *CreateToolbar(Object *editor) {
    struct MUIP_Toolbar_Description toolbarDesc[] = {
        { TDT_BUTTON, 'c', 0, NULL, "Cut", 0 },
        { TDT_BUTTON, 'x', 0, NULL, "Copy", 0 },
        { TDT_BUTTON, 'v', 0, NULL, "Paste", 0 },
        { TDT_END, 0, 0, NULL, NULL, 0 }
    };

    return ToolbarObject,
        MUIA_Toolbar_Description, toolbarDesc,
        MUIA_Toolbar_Editor, editor,
        End;
}

void UpdateStatusLine(Object *statusLine, const char *text) {
    set(statusLine, MUIA_InfoText_Contents, text);
}

void CleanupMUI(Object *app) {
    if (app) {
        MUI_DisposeObject(app);
    }
}