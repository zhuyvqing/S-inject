#pragma once
#include <iostream>
#include <Windows.h>
#include <vector>
#include <string>

#include "extern/ImGui/imgui.h"
#include "extern/ImGui/imgui_impl_win32.h"
#include "extern/ImGui/imgui_impl_dx11.h"

#include "include/utils/constant.hpp"
#include "include/app/Injector.hpp"
#include "include/app/format.hpp"
#include "include/utils/crypto.hpp"
#include "include/window/draw.hpp"

using namespace XInject::constant;

namespace XInject
{
    namespace MainWindow
    {
        // --- Injection method indices ---
        enum Method {
            MethodRemoteThread = 0,
            MethodApcQueue     = 1,
            MethodReflective   = 2,
            MethodContext      = 3,
            MethodPoolparty    = 4,
            MethodTestAll      = 5,
            MethodCount        = 6
        };

        // --- Test state machine ---
        enum class TestState { Pending, Running, Success, Failed };

        struct TestEntry {
            const char* name;
            const char* hint;
            TestState   state;
        };

        constexpr int kTestEntryCount = 3;

        inline TestEntry testEntries[kTestEntryCount] = {
            { "Remote Thread", "DLL file", TestState::Pending },
            { "APC Queue",     "DLL file", TestState::Pending },
            { "Reflective",    "DLL file", TestState::Pending },
        };

        inline bool testAllRunning = false;

        // --- UI state ---
        inline bool mainwndOpen = true;
        inline bool debugWnd = false;
        inline int  method = 0;
        inline int  poolpartyMethod = 0;
        inline bool needSeDebug = false;
        inline int  type = 0;
        inline int  pid = 0;
        inline DWORD chosenPid = 0;

        static char args[constant::maxStrSize] = {};

        // --- Public API ---
        bool setupUi();
        void doInject();
        void doTestAll();

        // --- UI helper functions (internal) ---
        void renderMethodSelector();
        void renderPoolpartyOptions();
        void renderTypeSelector();
        void renderProcessSelector();
        void renderFilePathInput(char* pathBuffer, size_t bufferSize);
        void renderTestAllPanel();
        void renderInjectPanel();
        void renderTestResultLine(const TestEntry& entry);

    } // namespace MainWindow

} // namespace XInject
