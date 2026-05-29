#include "include/app/network.hpp"

namespace XInject
{
    namespace net
    {
        std::string downloadFile(std::string url)
        {
            std::string buffer = "";
            HINTERNET hInternet = NULL;
            HINTERNET hConnect = NULL;

            hInternet = InternetOpenA(NULL, INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
            if (hInternet == NULL)
            {
                Error::error(L"Failed to initialize WinINet");
                return buffer;
            }

            DWORD flags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_SECURE | INTERNET_FLAG_IGNORE_REDIRECT_TO_HTTP;
            hConnect = InternetOpenUrlA(hInternet, url.c_str(), NULL, 0, flags, 0);
            if (hConnect == NULL)
            {
                InternetCloseHandle(hInternet);
                Error::error(L"Failed to open URL (ensure HTTPS is used)");
                return buffer;
            }

            char tempBuffer[4096];
            DWORD bytesRead = 0;
            while (InternetReadFile(hConnect, tempBuffer, sizeof(tempBuffer), &bytesRead) && bytesRead > 0)
            {
                buffer.append(tempBuffer, bytesRead);
            }
            InternetCloseHandle(hConnect);
            InternetCloseHandle(hInternet);

            return buffer;
        }
    }
}
