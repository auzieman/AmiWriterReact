#ifndef TOOLBAR_H
#define TOOLBAR_H

void create_toolbar(Object *window);
void update_toolbar_state(bool is_editing);
void handle_toolbar_action(int action_id);

#endif // TOOLBAR_H