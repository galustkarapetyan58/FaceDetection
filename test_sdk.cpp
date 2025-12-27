#include <iostream>
#include <string>
#include <windows.h>
#include <io.h>
#include "inspireface.h"
#include "herror.h"

// Exact copy of SDK's failing logic
std::wstring Utf8ToWideChar_SDK(const std::string& utf8str) {
    int size_required = MultiByteToWideChar(CP_UTF8, 0, utf8str.c_str(), (int)utf8str.size(), NULL, 0);
    std::wstring ws_translated_str(size_required, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8str.c_str(), (int)utf8str.size(), &ws_translated_str[0], size_required);
    return ws_translated_str;
}

bool IsExists_SDK(const std::string& path) {
    std::wstring ws_path = Utf8ToWideChar_SDK(path);
    int res = _waccess(ws_path.c_str(), 0);
    std::cout << "DEBUG: ws_path length = " << ws_path.length() << std::endl;
    return res == 0;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Usage: test_sdk <path>" << std::endl;
        return 1;
    }
    std::string path = argv[1];
    
    std::cout << "--- Local Debug of IsExists ---" << std::endl;
    std::cout << "Testing path: " << path << std::endl;
    if (IsExists_SDK(path)) {
        std::cout << "✅ Local IsExists: TRUE" << std::endl;
    } else {
        std::cout << "❌ Local IsExists: FALSE (Error: " << GetLastError() << ")" << std::endl;
    }

    std::cout << "--- Calling SDK HFLaunchInspireFace ---" << std::endl;
    HResult res = HFLaunchInspireFace(path.c_str());
    std::cout << "SDK Return Code: " << res << std::endl;
    
    return 0;
}
