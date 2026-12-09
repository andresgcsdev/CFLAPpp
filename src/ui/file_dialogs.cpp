#include "cflap/ui/file_dialogs.h"

#include "cflap/storage.h"

#include <commdlg.h>

namespace cflap::ui {
namespace {

constexpr char kFileFilter[] =
    "CFLAP++ LBA files (*.lba)\0*.lba\0All files (*.*)\0*.*\0\0";

bool showDialogError(std::string& error, const char* message) {
    if (CommDlgExtendedError() != 0) {
        error = message;
    }
    return false;
}

} // namespace

bool saveAutomatonDialog(HWND owner, const LbaAutomaton& automaton,
                         std::string& error) {
    error.clear();
    char path[MAX_PATH]{};
    OPENFILENAMEA dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = owner;
    dialog.lpstrFilter = kFileFilter;
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrDefExt = "lba";
    dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (!GetSaveFileNameA(&dialog)) {
        return showDialogError(error, "The save-file dialog could not be opened.");
    }
    return saveAutomatonFile(path, automaton, error);
}

bool loadAutomatonDialog(HWND owner, LbaAutomaton& automaton,
                         std::string& error) {
    error.clear();
    char path[MAX_PATH]{};
    OPENFILENAMEA dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = owner;
    dialog.lpstrFilter = kFileFilter;
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameA(&dialog)) {
        return showDialogError(error, "The open-file dialog could not be opened.");
    }
    return loadAutomatonFile(path, automaton, error);
}

} // namespace cflap::ui
