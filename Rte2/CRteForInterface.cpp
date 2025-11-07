#include "CRteForInterface.h"
#include "Config.h"
#include <Poco/Logger.h>
#include <Poco/FileChannel.h>
#include <Poco/Net/RemoteSyslogChannel.h>
#include <Poco/PatternFormatter.h>
#include <Poco/FormattingChannel.h>
#include "Poco/ConsoleChannel.h"
#include "Poco/AutoPtr.h"
#include <Poco/SplitterChannel.h>

#include "CWebServer.h"
#include "CDongle.h"

#include "cJSON.h"
#include "CResourceDataManager.h"
//#include "CallbackManager.h"


CRteForInterface::CRteForInterface()
{

}

CRteForInterface::~CRteForInterface()
{

}

int CRteForInterface::Init(void* hWnd, std::vector<std::string>& args)
{
    Config::CConfig::GetInstance().m_hWnd = hWnd;
    //加载配置文件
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
            Config::CConfig::GetInstance().SetKeepDays(atoi(args[14].c_str()));
            Config::CConfig::GetInstance().SetLevel(atoi(args[15].c_str()));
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
    Config::CConfig::GetInstance().Load();

    //初始化日志
    InitLog();

    //输出传入参数
    for (size_t i = 0; i < args.size(); i++)
    {
        Poco::Logger::get("RteLogger").debug("%s ", args[i]);
    }

    //启动线程加载3d场景以及web服务器

    _thread.start(*this);

	return 0;
}

void CRteForInterface::run()
{
    //加载rte场景
    CResourceDataManager& DataManager = CResourceDataManager::GetInstance();

    //CallbackManager _3dCallbackManager(DataManager);
    //_3dCallbackManager.Init();

    DataManager.Init(Config::CConfig::GetInstance().m_hWnd);


    //初始化加密
    std::string strIp;
    int nPort;
    Config::CConfig::GetInstance().GetAuInfo(strIp, nPort);
    RTE_AUTH::CDongle::GetInstance().Init(strIp.c_str(), nPort);
    RTE_AUTH::CDongle::GetInstance().setResourceManager(&DataManager);

    CWebServer webServer(DataManager);
    webServer.StartServer();

    // 等待终止信号
    m_event.wait();

    RTE_AUTH::CDongle::GetInstance().deInit();

    webServer.StopServer();
    DataManager.DeInit();
}

int CRteForInterface::deInit()
{
    m_event.set();
    _thread.join();
	return 0;
}

int CRteForInterface::InitLog()
{  // 创建一个Logger
    Poco::Logger& logger = Poco::Logger::get("RteLogger");

    // 创建一个文件通道
    Poco::AutoPtr<Poco::FileChannel> pFileChannel(new Poco::FileChannel);
    pFileChannel->setProperty("rotation", "2M");
    pFileChannel->setProperty("archive", "timestamp");
    pFileChannel->setProperty("path", "./log/rte2lib.log");

    int nKeepDays = Config::CConfig::GetInstance().GetKeepDays();
    if (nKeepDays <= 0)
        nKeepDays = 1;
    std::string strDays = std::to_string(nKeepDays) + " days";
    pFileChannel->setProperty("purgeAge", /*"10 days"*/strDays);

    // 创建一个PatternFormatter，并设置时间戳格式
    Poco::AutoPtr<Poco::PatternFormatter> pFormatter(new Poco::PatternFormatter);
    pFormatter->setProperty("pattern", "%Y-%m-%d %H:%M:%S.%i [%p] %t");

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

    return 0;
}