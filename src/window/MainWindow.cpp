#include "include/window/MainWindow.hpp"
#include <thread>
#include <cstdio>

using namespace XInject::constant;
using namespace XInject::Crypto;
using namespace XInject::Injector;

namespace XInject
{
    namespace MainWindow
    {
        // ===================================================================
        // UI Helper: Render injection method combo box
        // ===================================================================
        void renderMethodSelector()
        {
            ImGui::Text("Method       ");
            ImGui::SameLine();
            if (ImGui::Combo("##method", &method,
                "Remote Thread\0"
                "APC Queue\0"
                "Reflective\0"
                "Context(thread hijack)\0"
                "Poolparty\0"
                "Test all\0", MethodCount))
            {
                type = 0;
            }
        }

        // ===================================================================
        // UI Helper: Render Poolparty-specific options
        // ===================================================================
        void renderPoolpartyOptions()
        {
            ImGui::Text("PoolParty");
            ImGui::SameLine();
            ImGui::Combo("##poolparty_type", &poolpartyMethod,
                "WorkerFactoryStartRoutineOverwrite\0"
                "RemoteTpWorkInsertion\0"
                "RemoteTpWaitInsertion\0"
                "RemoteTpIoInsertion\0"
                "RemoteTpAlpcInsertion\0"
                "RemoteTpJobInsertion\0"
                "RemoteTpDirectInsertion\0"
                "RemoteTpTimerInsertion\0", 5);
            ImGui::SameLine();
            ImGui::Checkbox("SeDebug", &needSeDebug);
        }

        // ===================================================================
        // UI Helper: Render type combo box based on selected method
        // ===================================================================
        void renderTypeSelector()
        {
            ImGui::Text("Type            ");
            ImGui::SameLine();

            switch (method)
            {
            case MethodRemoteThread:
            case MethodApcQueue:
                ImGui::Combo("##type", &type, "DLL file\0shellcode\0shellcode file\0", 3);
                break;
            case MethodReflective:
                ImGui::Combo("##type", &type, "DLL file\0url\0", 2);
                break;
            case MethodContext:
                ImGui::Combo("##type", &type, "shellcode\0shellcode file\0", 2);
                break;
            case MethodPoolparty:
                ImGui::Combo("##type", &type, "shellcode\0shellcode file\0", 2);
                break;
            default:
                ImGui::Combo("##type", &type, "\0", 0);
                break;
            }
        }

        // ===================================================================
        // UI Helper: Render process list combo box
        // ===================================================================
        void renderProcessSelector()
        {
            ImGui::Text("Process   ");
            ImGui::SameLine();

            static std::vector<std::string> itemList;

            if (ImGui::BeginCombo("##process", itemList.empty() ? "choose process" : itemList[pid].c_str()))
            {
                std::vector<ProcessInfo> infoList = Injector::listInjectable();

                if (ImGui::IsWindowAppearing())
                {
                    itemList.clear();
                    infoList = Injector::listInjectable();

                    for (const auto& info : infoList)
                    {
                        char formatted[256];
                        std::string nameUtf8 = Crypto::WstringToUTF8(info.processName);
                        std::snprintf(formatted, sizeof(formatted), "%-8lu%s",
                            static_cast<unsigned long>(info.pid), nameUtf8.c_str());
                        itemList.push_back(formatted);
                    }
                }

                for (int i = 0; i < static_cast<int>(itemList.size()); ++i)
                {
                    bool isSelected = (pid == i);
                    if (ImGui::Selectable(itemList[i].c_str(), isSelected))
                    {
                        pid = i;
                        chosenPid = infoList[i].pid;
                    }
                    if (isSelected)
                    {
                        ImGui::SetItemDefaultFocus();
                    }
                }
                ImGui::EndCombo();
            }
        }

        // ===================================================================
        // UI Helper: Render file path input with "file" browse button
        // ===================================================================
        void renderFilePathInput(char* pathBuffer, size_t bufferSize)
        {
            ImGui::Text("Args            ");
            ImGui::SameLine();
            ImGui::InputText("##arg", pathBuffer, bufferSize);
            ImGui::SameLine();

            if (ImGui::Button("file"))
            {
                OPENFILENAMEA ofn;
                ZeroMemory(&ofn, sizeof(ofn));
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = NULL;
                ofn.lpstrFilter = "All Files\0*.*\0";
                ofn.lpstrFile = pathBuffer;
                ofn.nMaxFile = MAX_PATH;
                ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
                ofn.lpstrDefExt = "";
                GetOpenFileNameA(&ofn);
            }
        }

        // ===================================================================
        // UI Helper: Render a single test result line with status indicator
        // ===================================================================
        void renderTestResultLine(const TestEntry& entry)
        {
            ImU32 color;
            const char* statusText;

            switch (entry.state) {
            case TestState::Pending: color = IM_COL32(128, 128, 128, 255); statusText = "Pending";    break;
            case TestState::Running: color = IM_COL32(255, 255,   0, 255); statusText = "Running..."; break;
            case TestState::Success: color = IM_COL32(  0, 255,   0, 255); statusText = "OK";         break;
            case TestState::Failed:  color = IM_COL32(255,   0,   0, 255); statusText = "Failed";     break;
            }

            XInject::Drawer::drawCircle(color);
            ImGui::Text("%s", entry.name);
            ImGui::SameLine();
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(color), "[%s]", statusText);
            ImGui::SameLine();
            ImGui::TextDisabled("(%s)", entry.hint);
        }

        // ===================================================================
        // UI Helper: Render the "Test All" panel
        // ===================================================================
        void renderTestAllPanel()
        {
            ImGui::Text("Test All Functions Mode");

            renderFilePathInput(args, constant::maxStrSize);

            for (int i = 0; i < kTestEntryCount; ++i)
            {
                renderTestResultLine(testEntries[i]);
            }

            ImGui::Separator();

            if (testAllRunning) {
                ImGui::BeginDisabled();
                ImGui::Button("Testing...");
                ImGui::EndDisabled();
            }
            else {
                if (ImGui::Button("Test All")) {
                    MainWindow::doTestAll();
                }
            }
        }

        // ===================================================================
        // UI Helper: Render the normal inject panel
        // ===================================================================
        void renderInjectPanel()
        {
            renderFilePathInput(args, constant::maxStrSize);

            if (ImGui::Button("Inject"))
            {
                MainWindow::doInject();
            }
        }

        // ===================================================================
        // Main UI entry point
        // ===================================================================
        bool setupUi()
        {
            if (!mainwndOpen)
                return false;

            ImGui::Begin("X-inject", &mainwndOpen);

            renderMethodSelector();

            if (method == MethodPoolparty)
                renderPoolpartyOptions();

            if (method != MethodTestAll)
                renderTypeSelector();

            renderProcessSelector();

            if (method == MethodTestAll)
                renderTestAllPanel();
            else
                renderInjectPanel();

            ImGui::End();
            return true;
        }

        // ===================================================================
        // Injection dispatch
        // ===================================================================
        void doInject()
        {
            switch (method)
            {
            case MethodRemoteThread:
                Injector::remoteThreadInject(chosenPid, type, args);
                break;
            case MethodApcQueue:
                Injector::apcInject(chosenPid, type, args);
                break;
            case MethodReflective:
                Injector::reflectInject(chosenPid, type, args);
                break;
            case MethodContext:
                Injector::contextInject(chosenPid, type, args);
                break;
            case MethodPoolparty:
                Injector::poolPartyInject(chosenPid, type, poolpartyMethod, args, needSeDebug);
                break;
            default:
                break;
            }
        }

        // ===================================================================
        // Test All: run each injection method sequentially on a background thread
        // ===================================================================
        void doTestAll()
        {
            testAllRunning = true;
            for (int i = 0; i < kTestEntryCount; ++i)
                testEntries[i].state = TestState::Pending;

            DWORD targetPid = chosenPid;
            std::string arg(args);

            std::thread([targetPid, arg]() {
                testEntries[0].state = TestState::Running;
                testEntries[0].state = Injector::remoteThreadInject(targetPid, 0, arg)
                    ? TestState::Success : TestState::Failed;

                testEntries[1].state = TestState::Running;
                testEntries[1].state = Injector::apcInject(targetPid, 0, arg)
                    ? TestState::Success : TestState::Failed;

                testEntries[2].state = TestState::Running;
                testEntries[2].state = Injector::reflectInject(targetPid, 0, arg)
                    ? TestState::Success : TestState::Failed;

                testAllRunning = false;
            }).detach();
        }

    } // namespace MainWindow

} // namespace XInject
