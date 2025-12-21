#ifndef MUI_HELPERS_H
#define MUI_HELPERS_H

#include <MUI/MUI.h>

Object *CreateToolbar(Object *parent);
Object *CreateStatusLine(Object *parent);
Object *CreateTextEditor(Object *parent);
void SetupMUIComponents(Object *app);

#endif // MUI_HELPERS_H