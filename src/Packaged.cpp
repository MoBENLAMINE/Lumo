#include "Packaged.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <appmodel.h>
#endif

namespace Packaged {

bool isPackaged() {
#ifdef Q_OS_WIN
    static const bool packaged = [] {
        UINT32 length = 0;
        // Outside a package this answers APPMODEL_ERROR_NO_PACKAGE; inside one, a buffer that is too small.
        return GetCurrentPackageFullName(&length, nullptr) != APPMODEL_ERROR_NO_PACKAGE;
    }();
    return packaged;
#else
    return false;
#endif
}

}
