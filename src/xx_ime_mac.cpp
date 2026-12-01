#ifdef __APPLE__
#include <Carbon/Carbon.h>

namespace xx {

    void MacSelectASCIIInputSource() {
        TISInputSourceRef source = TISCopyCurrentASCIICapableKeyboardLayoutInputSource();
        if (!source) {
            source = TISCopyCurrentASCIICapableKeyboardInputSource();
        }
        if (source) {
            TISSelectInputSource(source);
            CFRelease(source);
        }
    }

}
#endif
