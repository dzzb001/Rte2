#include "CMyHotHey.h"

#ifdef WIN32
#include <Windows.h>
#endif

#include <SceneCore/interface/Interface.h>


bool CMyHotHey::Start()
{
    threadMessage.start(*this);
    return true;
}
bool CMyHotHey::End()
{
    threadMessage.join();
    return true;
}

bool CMyHotHey::HandleHotkey(int hotkeyId)
{
    switch (hotkeyId)
    {
    case 10002:
    {
        std::string jsonData;
        if (m_bShowFPM) {
            jsonData = R"(
        {
            "event": "FirstPersonManipultor",
            "method": "control",
            "operate": {
            "_displayLabel": false
            }
        }
            )";
            m_bShowFPM = false;

        }
        else {
            jsonData = R"(
        {
            "event": "FirstPersonManipultor",
            "method": "control",
            "operate": {
            "_displayLabel": true
            }
        }
            )";
            m_bShowFPM = true;
        }
        std::string strResult;
        int nRet = Interface::eventHandle(jsonData, strResult);
   }
        break;
    default:
        break;
    }
    return true;
}

void CMyHotHey::run()
{
#ifdef WIN32
    HWND hWnd = NULL; // 窗口句柄设置为 NULL

    if (!RegisterHotKey(NULL, 10001, MOD_CONTROL /*| MOD_SHIFT*/, VK_F1))
    {
        std::cerr << "Failed to register hotkey." << std::endl;
        return ;
    }

    if (!RegisterHotKey(NULL, 10002, MOD_CONTROL /*| MOD_SHIFT*/, VK_F2))
    {
        std::cerr << "Failed to register hotkey." << std::endl;
        return;
    }

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0))
    {
        if (msg.message == WM_HOTKEY)
        {
            int hotkeyId = LOWORD(msg.wParam); // 获取热键ID
            if (hotkeyId == 10001)
            {
                break;
            }
            else {
                HandleHotkey(hotkeyId);
            }
        }

        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // 注销热键
    UnregisterHotKey(hWnd, 10001);
    UnregisterHotKey(hWnd, 10002);
#endif
}