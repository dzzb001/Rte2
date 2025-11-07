#include "CRteApp.h"
#include "CWebServer.h"

#include <Poco/Logger.h>
#include <Poco/FileChannel.h>
#include <Poco/Net/RemoteSyslogChannel.h>
#include "Poco/PatternFormatter.h"
#include "Poco/FormattingChannel.h"
#include "Poco/ConsoleChannel.h"
#include "Poco/AutoPtr.h"
#include <Poco/SplitterChannel.h>

#include <Poco/LoggingFactory.h>
#include <Poco/LoggingFactory.h>

#include <Poco/DateTimeFormat.h>
#include <Poco/DateTimeFormatter.h>

#include <Poco/DateTime.h>
#include <Poco/DateTimeFormatter.h>
#include "Poco/Timezone.h"
#include "Poco/Timestamp.h"


#include "CDongle.h"
#include "Config.h"
#include "cJSON.h"
#include "CResourceDataManager.h"

#ifdef __WINDOWS__
#include <Windows.h>
#include "resource.h"
#endif

#include <Poco/File.h>
#include <Poco/Path.h>

using namespace Poco;
using namespace Poco::Util;
using namespace Poco::Net;

#define RTE2_VERSION "6.0.1"

#ifdef _WIN32
#include <DbgHelp.h>
#pragma comment(lib, "dbghelp.lib")

void CreateDumpFile(char* lpstrDumpFilePathName, EXCEPTION_POINTERS* pException)
{
    HANDLE hDumpFile = CreateFileA(lpstrDumpFilePathName, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

    MINIDUMP_EXCEPTION_INFORMATION dumpInfo;
    dumpInfo.ExceptionPointers = pException;
    dumpInfo.ThreadId = GetCurrentThreadId();
    dumpInfo.ClientPointers = TRUE;

    MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), hDumpFile, MiniDumpNormal, &dumpInfo, NULL, NULL);
    CloseHandle(hDumpFile);
}

LONG ApplicationCrashHandler(EXCEPTION_POINTERS* pException)
{
    char szDumpDir[MAX_PATH] = { 0 };
    char szDumpFile[MAX_PATH] = { 0 };
    char szMsg[MAX_PATH] = { 0 };
    SYSTEMTIME	stTime = { 0 };

    GetLocalTime(&stTime);
    ::GetCurrentDirectoryA(MAX_PATH, szDumpDir);
    std::string dumpPath = szDumpDir;
    dumpPath += "\\dump";

    Poco::File dir(dumpPath);
    dir.createDirectory();  // 创建单级目录
    //Tool::CFileEx::CreateFolder(dumpPath.c_str());

    sprintf(szDumpFile, "%s\\dump\\%04d%02d%02d_%02d%02d%02d.dmp", szDumpDir,
        stTime.wYear, stTime.wMonth, stTime.wDay,
        stTime.wHour, stTime.wMinute, stTime.wSecond);
    CreateDumpFile(szDumpFile, pException);

    sprintf(szMsg, "I'm so sorry, but the program crashed.\r\ndump file : %s", szDumpFile);
    FatalAppExitA(-1, szMsg);

    return EXCEPTION_EXECUTE_HANDLER;
}

//使能写dump文件功能
void EnableAutoDump()
{
    SetUnhandledExceptionFilter((LPTOP_LEVEL_EXCEPTION_FILTER)ApplicationCrashHandler);
}
#endif

CRteApp::CRteApp()
{

}

CRteApp::~CRteApp()
{

}

void CRteApp::setIcon()
{
#ifdef __WINDOWS__
    // 设置主程序图标
    HINSTANCE hInstance = GetModuleHandle(NULL);
    HICON hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_ICON1));
    SendMessage(HWND_DESKTOP, WM_SETICON, ICON_BIG, (LPARAM)hIcon);
#endif
}
void CRteApp::initialize(Application& self)
{
    // 设置主程序图标
    setIcon();

    // 调用基类的 initialize() 函数
    ServerApplication::initialize(self);

#ifdef __WINDOWS__
#ifdef NDEBUG
    // 获取应用程序主窗口句柄
    //HWND hwnd = GetConsoleWindow();


    ////隐藏窗口
    //ShowWindow(hwnd, SW_HIDE); // 或者使用 SW_MINIMIZE 最小化窗口
#endif
#endif
}

void testDate()
{
    // 获取当前时间
    int utcOffset = Timezone::utcOffset();
    Timestamp tm;
    Timespan eightHours = Timespan(0, 8, 0, 0, 0);
    Poco::DateTime now;
    Poco::DateTime now_cur = now + eightHours;

    // 格式化当前时间为字符串
    std::string formattedDateTime = Poco::DateTimeFormatter::format(now_cur, "%Y-%m-%d %H:%M:%S %Z");
    // 输出格式化后的时间
    std::cout << "Current time in Beijing: " << formattedDateTime << std::endl;
}

int CRteApp::InitLog()
{
    Poco::Path path;
    std::string curPath = path.current();
    curPath += "log";
    Poco::File file(curPath);

    if (!file.exists())
    {
        file.createDirectory();
    }

    // 创建一个Logger
    Poco::Logger& logger = Poco::Logger::get("RteLogger");

    // 创建一个文件通道
    Poco::AutoPtr<Poco::FileChannel> pFileChannel(new Poco::FileChannel);
    pFileChannel->setProperty("rotation", "5M");
    pFileChannel->setProperty("archive", "timestamp");
    pFileChannel->setProperty("path", "./log/rte2.log");
    //pFileChannel->setProperty("path", "./test_data/rte2.log");

    int nKeepDays = Config::CConfig::GetInstance().GetKeepDays();
    if (nKeepDays <= 0)
        nKeepDays = 1;
    std::string strDays = std::to_string(nKeepDays) + " days";
    pFileChannel->setProperty("purgeAge", /*"10 days"*/strDays);


    // 创建一个PatternFormatter，并设置时间戳格式
    Poco::AutoPtr<Poco::PatternFormatter> pFormatter(new Poco::PatternFormatter);
    pFormatter->setProperty("pattern", "%Y-%m-%d %H:%M:%S.%i [%p] %t");
    pFormatter->setProperty("times", "local");

    // 创建一个FormattingChannel，并将PatternFormatter和FileChannel关联起来
    Poco::AutoPtr<Poco::FormattingChannel> pFormattingChannel(new Poco::FormattingChannel(pFormatter, pFileChannel));

    // 创建一个ConsoleChannel作为控制台输出通道
    Poco::AutoPtr<Poco::ConsoleChannel> pConsoleChannel(new Poco::ConsoleChannel);
    Poco::AutoPtr<Poco::FormattingChannel> pFormattingChannel2(new Poco::FormattingChannel(pFormatter, pConsoleChannel));

    // 将FormattingChannel和ConsoleChannel添加到SplitterChannel中
    Poco::AutoPtr<Poco::SplitterChannel> pSplitterChannel(new Poco::SplitterChannel);
    pSplitterChannel->addChannel(pFormattingChannel);
    pSplitterChannel->addChannel(pFormattingChannel2);

    // 创建一个远程syslog通道
    //Poco::AutoPtr<Poco::Net::RemoteSyslogChannel> pSyslogChannel(new Poco::Net::RemoteSyslogChannel);
    // 将SplitterChannel和SyslogChannel添加到Logger中

    logger.setChannel(pSplitterChannel);

    // 设置日志等级
    switch (Config::CConfig::GetInstance().GetLevel())
    {
    case 0:
        logger.setLevel(Poco::Message::PRIO_ERROR);
        break;
    case 1:
        logger.setLevel(Poco::Message::PRIO_WARNING);
        break;
    case 2:
        logger.setLevel(Poco::Message::PRIO_INFORMATION);
        break;
    case 3:
        logger.setLevel(Poco::Message::PRIO_DEBUG);
        break;
    default:
        logger.setLevel(Poco::Message::PRIO_ERROR);
        break;
    }

    // 记录日志，消息将同时发送到文件、控制台和远程syslog服务器
    Poco::Logger::get("RteLogger").information("********** RTE2.0 START *********");
    Poco::Logger::get("RteLogger").error("********** RTE2.0 VERSION %s *********",std::string(RTE2_VERSION));
    
    return 0;
}

/*
    poco 日志输出非常耗时，所以为了不影响性能尽量不要使用debug等级，减少日志输出
*/

int CRteApp::main(const std::vector<std::string>& args)
{
     Config::CConfig::GetInstance().Load();
    if (args.size() < 2)
    {
        Poco::Logger::get("RteLogger").error("params invalid, argc %d", (int)args.size());
        return 0;
    }

    if (args.size() > 2) {
        Config::CConfig::GetInstance().SetAppId(args[0].c_str());
        Config::CConfig::GetInstance().SetToken(args[1].c_str());
        Config::CConfig::GetInstance().SetWebIp(args[2].c_str());
        Config::CConfig::GetInstance().SetConsulIp(args[3].c_str());
        Config::CConfig::GetInstance().SetPMSIp(args[3].c_str());
        Config::CConfig::GetInstance().SetRedisIp(args[3].c_str());
        Config::CConfig::GetInstance().SetConsulPort(atoi(args[4].c_str()));
        Config::CConfig::GetInstance().SetPMSPort(atoi(args[5].c_str()));
        Config::CConfig::GetInstance().SetRedisPort(atoi(args[6].c_str()));
        Config::CConfig::GetInstance().SetRedisAuth(args[7].c_str());
        Config::CConfig::GetInstance().SetVacIp(args[8].c_str());
        Config::CConfig::GetInstance().SetVacPort(atoi(args[9].c_str()));

        if (args.size() >= 14) {
            Config::CConfig::GetInstance().m_rect.left = atoi(args[10].c_str());
            Config::CConfig::GetInstance().m_rect.top = atoi(args[11].c_str());
            Config::CConfig::GetInstance().m_rect.right = atoi(args[12].c_str());
            Config::CConfig::GetInstance().m_rect.bottom = atoi(args[13].c_str());
        }

        if (args.size() >= 16) {
            if (!Config::CConfig::GetInstance().GetLogLocalEnable()) {
                Config::CConfig::GetInstance().SetKeepDays(atoi(args[14].c_str()));
                Config::CConfig::GetInstance().SetLevel(atoi(args[15].c_str()));
            }
        }

        if (args.size() >= 18) {
            Config::CConfig::GetInstance().SetAuInfo(args[16].c_str(), atoi(args[17].c_str()));
        }

        if (args.size() >= 20)
        {
            Config::CConfig::GetInstance().SetLogServerInfo(args[18].c_str(), atoi(args[19].c_str()));
        }

        if (args.size() >= 21) {
            Config::CConfig::GetInstance().m_eSceneMode = atoi(args[20].c_str());
        }

        if (args.size() >= 22) {
            Config::CConfig::GetInstance().m_bEnableVac = atoi(args[21].c_str());
        }

        if (args.size() >= 24)
        {
            Config::CConfig::GetInstance().SetResourceInfo(args[22].c_str(), atoi(args[23].c_str()));
        }
        
        if (args.size() >= 25)
        {
            Config::CConfig::GetInstance().SetOpenVerse(atoi(args[24].c_str()));
        }
    }
    else {
        //其余参数读取配置文件
        Config::CConfig::GetInstance().SetAppId(args[0].c_str());
        Config::CConfig::GetInstance().SetToken(args[1].c_str());
    }

    //加载配置文件
    //Config::CConfig::GetInstance().Load();

    //初始化日志
    InitLog();

    //输出传入参数
    for (int i = 0; i < args.size(); i++)
    {
        Poco::Logger::get("RteLogger").debug("index %d %s ",i, args[i]);
    }

    Poco::Util::Application& app = Poco::Util::Application::instance();

    //加载rte场景
    CResourceDataManager &DataManager = CResourceDataManager::GetInstance();
    
    DataManager.Init();

    //初始化加密
    RTE_AUTH::CDongle::GetInstance().Init(args[16].c_str(), atoi(args[17].c_str()));
    RTE_AUTH::CDongle::GetInstance().setResourceManager(&DataManager);

    CWebServer webServer(DataManager);
    webServer.StartServer(); 
    
    //m_hotHey.Start();
    m_hotHey.run();  //ctrl+F1 退出消息循环

    std::cout << "wait for termination 0" << std::endl;
    // 等待终止信号
    waitForTerminationRequest();
    //m_hotHey.End();
    std::cout << "wait for termination 1" << std::endl;

    RTE_AUTH::CDongle::GetInstance().deInit();

    webServer.StopServer();
    std::cout << "wait for termination 2" << std::endl;
    DataManager.DeInit();
    std::cout << "rte exit" << std::endl;

    return 0;
}