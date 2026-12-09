#include "cflap/ui/gui.h"

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    return cflap::ui::runGui(instance, showCommand);
}
