#include "CResourceDataManager.h"
#include "Poco/Net/HTTPClientSession.h"
#include "Poco/Net/HTTPRequest.h"
#include "Poco/Net/HTTPResponse.h"
#include <Poco/URI.h>
#include "Poco/StreamCopier.h"
#include "Poco/Logger.h"
#include "Poco/Format.h"
#include "Poco/Stopwatch.h"
#include <Poco/Path.h>
#include "cJSON.h"
#include "Config.h"
#include <iostream>
#include <sstream>

#include <SceneCore/interface/Interface.h>
#include "RteBase.h"
#include "common.h"
#include "DataCoreInterface.h"

#ifdef WIN32
#include <osgViewer/api/Win32/GraphicsWindowWin32>
#endif

#include<osgViewer/CompositeViewer>
#include<osgViewer/ViewerEventHandlers>


#ifdef WIN32
#pragma comment(lib, "imm32.lib")
#endif

using Poco::Net::HTTPClientSession;
using Poco::Net::HTTPRequest;
using Poco::Net::HTTPResponse;
using Poco::Net::HTTPMessage;
using Poco::StreamCopier;

using namespace RTE;

CResourceDataManager CResourceDataManager::s_ResourceDataManager;

CResourceDataManager::CResourceDataManager() : m_nWndWidth(0)
, m_nWndHeight(0)
{
}

CResourceDataManager::~CResourceDataManager()
{
}

void CResourceDataManager::test()
{
    cJSON* pRetJosn = cJSON_CreateObject();
    std::vector<std::string> vecLockIds;
    vecLockIds.push_back("0123456");
    vecLockIds.push_back("123456");
    vecLockIds.push_back("1110002");
    
    if (vecLockIds.size() > 0)
    {
        cJSON* lockIds = cJSON_CreateArray();

        for (size_t i = 0; i < vecLockIds.size(); i++)
        {
            cJSON_AddItemToArray(lockIds, cJSON_CreateString(vecLockIds[i].c_str()));
        }
        cJSON_AddItemToObject(pRetJosn, "lockIds", lockIds);
    }

    char* pOut = cJSON_Print(pRetJosn);

    std::string jsonData = R"(
        {
		"tags":"123"
	    }
    )";

    cJSON*p = cJSON_Parse(jsonData.c_str());
    if (p)
    {
        cJSON* tags = cJSON_GetObjectItem(p, "tags");
        if (tags) {
            if (cJSON_IsArray(tags)) {
                int nSize = cJSON_GetArraySize(tags);
                for (size_t i = 0; i < nSize; i++)
                {
                    cJSON_DeleteItemFromArray(tags, i);
                    i--;
                    nSize--;
                }

            }
        }
        cJSON_Delete(tags);
    }

#if 0
#if 0
    std::string strResones;
   /* "Tag": {
        "tags": ["path"]

    }*/
    //getTag("{\"tags\":[\"1111\"]}", strResones);
    getTag("{\"tags\":[]}", strResones);

    std::cout << "test()++++++++++++++" << std::endl;
    std::cout << strResones.c_str() << std::endl;
    std::cout << "test()++++++++++++++" << std::endl;
#endif
    std::string jsonData = R"(
        {
		"view": true,
		"type": [26,27],
		"guid": [],             //空不做判断
		"foreignKey":[],        //空key 为"[]"
		"tags":["1111","222"],  //空key 为"[]"
		"area":{
		    "point": {
			    "w": 1.0,
			    "x": 116.38863941993556,
			    "y": 39.90365656287492,
			    "z": 0.03636673651635647
                }
		},
		"name":["poi","yunzhou"],
		"@FCondition": ["view","!area","tags", "type","foreignKey","guid"],
		"@Condition": ["name{}"],
		"@Column": [{ "id": "id"},{"elementData":["_bbCenterWorldPos","_pulseColor"]}]
	}
    )";

    std::string jsonData4 = R"(
        { 
		    "view": true,
		    "@FCondition": ["view"],
		    "@Column": [{ "guid": "guid"},{"type":"type"},{"name":"name"},{ "tagList": "tagList"},{"elementData":["_displayModel","_iveTrans","_uiName"]}]
	    }
    )";
    std::string jsonData2 = R"(
        {   
            "type": [3],
            "tagList": ["1111","222"],
            "guid": [],
            "name": ["poi","yunzhou"],
		    "@FCondition": ["guid","type"],
		    "@Condition": ["name{}"],
		    "@Column": [{ "guid": "guid"},{"type":"type"},{"name":"name"},{ "tagList": "tagList"},{"elementData":["_displayModel","_iveTrans","_uiName"]}]
	    }
    )";

    std::string jsonData3 = R"(
        {   
            "guid": ["e527b6ff-e297-03ab-503e-d21e55af77da","30d0ffef-04e5-4db9-87b2-abb1c7348a84"],
		    "@FCondition": ["guid"],
		    "@Column": [{ "guid": "guid"},{"elementData":["_displayModel","_iveTrans","_uiName"]}]
	    }
    )";

    std::string strResone;

    Poco::Stopwatch watch;
    watch.start();
    char buf[64] = { 0 };

    getElement(jsonData4, strResone);

    int diff = watch.elapsed();
    sprintf(buf, "%d", diff);
    Poco::Logger::get("RteLogger").error("conditionPaser usetime: %s", std::string(buf));
#endif
}

int CResourceDataManager::InitVac()
{
    // 获取当前程序所在的路径
    Poco::Path currentPath = Poco::Path::current();
    // 获取路径的字符串表示
    std::string currentPathStr = currentPath.toString();
    std::string vacIp = Config::CConfig::GetInstance().GetVacIp();
    int nVacPort = Config::CConfig::GetInstance().GetVacPort();
    bool bEnableVac = Config::CConfig::GetInstance().GetVacEnable();
    Interface::initVideoDecodeSDK(currentPathStr.c_str(), vacIp.c_str(), nVacPort, bEnableVac);
    Poco::Logger::get("RteLogger").debug("currentpath %s,vacip %s,vacport %d,vacenable %d", currentPathStr, vacIp, nVacPort, (int)bEnableVac);
    return 0;
}
int CResourceDataManager::Init(void* hwnd)
{
    m_hWnd = hwnd;

    //注册web回调接口
    RegistWebCallback();

    //获取token, sid
    do
    {
        if (GetTaskIdCurrentScenceInfo())
            break;
        //pms 获取资源,获取场景详情
        std::string strSceneDetails;
        if (GetSceneDetailsFormatBuild(strSceneDetails))
            break;

        //初始化data core
        std::string strIp;
        int nPort;
        Config::CConfig::GetInstance().GetResourceInfo(strIp, nPort);
        DataCore::Init(Config::CConfig::GetInstance().GetAppId().c_str(),
            m_strPorjectId.c_str(),
            m_strSenceId.c_str(),
            strIp.c_str(),
            nPort,
            strSceneDetails.c_str());
        DataCore::RegisterCallback(&CResourceDataManager::redis_data_callback_s, this);

    } while (0);

    InitVac();
    Start3DView();
    InitRedis();
    return 0;
}

int CResourceDataManager::DeInit()
{
    Stop3DView();
    return 0;
}

void CResourceDataManager::InitRedis()
{
    std::string strIp = Config::CConfig::GetInstance().GetRedisIp();
    unsigned short nPort = Config::CConfig::GetInstance().GetRedisPort();
    std::string strAuth = Config::CConfig::GetInstance().GetRedisAuth();
    m_redis.connect(strIp, nPort, strAuth);
}

void CResourceDataManager::run_normal()
{
    // 初始化OSG视图器
    Config::mRECT rect;
    Config::CConfig::GetInstance().GetRect(rect);

    m_pViewer = dynamic_cast<osgViewer::View*> (Interface::createViewerRTE2(m_hWnd, rect.left, rect.top, rect.right + rect.left, rect.bottom, 16, false, false).get());
    m_pViewerSlave = dynamic_cast<osgViewer::View*> (Interface::createViewerRTE2(/*m_hWnd*/NULL, 0, 0, 1, 1, 16, false, false).get());

    m_nWndWidth = rect.right;
    m_nWndHeight = rect.bottom;

    std::string ip;
    int nPort = 0;
    Config::CConfig::GetInstance().GetLogServerInfo(ip, nPort);

    // 获取当前程序所在的路径
    Poco::Path currentPath = Poco::Path::current();
    // 获取路径的字符串表示
    std::string currentPathStr = currentPath.toString();

    currentPathStr += "3d_resources";

    bool bEnableVerse = Config::CConfig::GetInstance().m_bVerse;
    Interface::initSyzEarth3D(m_pViewer, ip.c_str(), nPort, currentPathStr.c_str(), false, bEnableVerse);
    Interface::initSyzEarth2D(m_pViewerSlave, true);

    ESceneMode mode = (ESceneMode)Config::CConfig::GetInstance().GetSecenMode();

    Interface::setSceneMode(mode);
    Poco::Logger::get("RteLogger").debug("SceneMode %d", (int)mode);

    #ifdef WIN32
    //////解决中文卡死问题
    osgViewer::GraphicsWindowWin32* gw = m_pViewer->getCamera()->getGraphicsContext() ? dynamic_cast<osgViewer::GraphicsWindowWin32*>(m_pViewer->getCamera()->getGraphicsContext()) : nullptr;
    if (gw)
    {
        ImmAssociateContext(gw->getHWND(), nullptr);
    }
    #endif
    //设置成多线程渲染模式
    if (Interface::getMainViewer())
    {
        osgViewer::ViewerBase* viewbase = static_cast<osgViewer::ViewerBase*> (Interface::getMainViewer());
        if (viewbase)
            viewbase->setThreadingModel(osgViewer::ViewerBase::ThreadingModel::CullDrawThreadPerContext);
    }

    DataCore::loadModelsTo3DEngine();
    m_bSyzInterfaceInit = true;
    while (1) {
        Interface::singleFrame();
        if (!m_bRunning) {
            Interface::close();
            break;
        }
    }
}

/*******************************************************************************
* 函数名称：
* 功能描述：设置cpu亲和性，目前只适用于windows。
* 输入参数：
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

void CResourceDataManager::SetThreadAffinityfor3D()
{
#ifdef WIN32
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    unsigned int numprocessors = sysInfo.dwNumberOfProcessors;

     // 获取线程 ID
    DWORD id = GetCurrentThreadId();
    HANDLE hThread = OpenThread(THREAD_ALL_ACCESS, FALSE, id);

    if (hThread != NULL)
    {
        DWORD_PTR affinityMask = 0x0;
        DWORD_PTR maskBit = 0x1;

        for (size_t i = 0; i < numprocessors; i++)
        {
            affinityMask |= (maskBit << i);
        }

        //affinityMask = 0x08;  // 例如，将线程绑定到一个 CPU 核心
        DWORD_PTR res = SetThreadAffinityMask(hThread, affinityMask);
        int nRet = 0;
        // return value 1 means call is ignored ( 9x/ME/SE )
        if (res == 1) nRet = -1;
        // return value 0 is failure
        nRet = (res == 0) ? GetLastError() : 0;
    }
    else
    {
        // 处理未能获取线程句柄的情况
    }
#endif
}
void CResourceDataManager::run()
{
    run_normal();
}

/*******************************************************************************
* 函数名称：
* 功能描述：注册rte对外处理的所有web接口处理函数
* 输入参数：
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

void CResourceDataManager::RegistWebCallback()
{
   // 注册 Tag 方法
    CWebCallbackInterface::GetInstance().RegistGetMethod("TagList", [&](std::string request, std::string& strResponse) {
        this->getTagList(request, strResponse);
        });
    CWebCallbackInterface::GetInstance().RegistGetMethod("Tag", [&](std::string request, std::string& strResponse) {
        this->getTag(request, strResponse);
        });
    CWebCallbackInterface::GetInstance().RegistUpdateMethod("Tag", [&](std::string request, std::string& strResponse)->int {
        return this->updateTag(request, strResponse);
        });

    //注册元素相关web接口
    CWebCallbackInterface::GetInstance().RegistGetMethod("Element", [&](std::string request, std::string& strResponse) {
        this->getElement(request, strResponse);
        });

    CWebCallbackInterface::GetInstance().RegistUpdateMethod("Element", [&](std::string request, std::string& strResponse)->int {
        return this->updateElement(request, strResponse);
        });

    CWebCallbackInterface::GetInstance().RegistDeleteMethod("Element", [&](std::string request, std::string& strResponse)->int {
        return this->deleteElement(request, strResponse);
        });

    CWebCallbackInterface::GetInstance().RegistAddMethod("Element", [&](std::string request, std::string& strResponse)->int {
        return this->addElement(request, strResponse);
        });

    CWebCallbackInterface::GetInstance().RegistControlMethod("Element", [&](std::string request, std::string& strResponse)->int {
        return this->controlElement(request, strResponse);
        });

    //注册获取tree web接口
    CWebCallbackInterface::GetInstance().RegistGetMethod("ElementTree", [&](std::string request, std::string& strResponse) {
        this->getElementTree(request, strResponse);
        });


    //注册元素通用接口 elementGeneralInterface 
    CWebCallbackInterface::GetInstance().RegistGetMethod("ElementGeneralInterface", [&](std::string request, std::string& strResponse) {
        this->getElementGeneralInterface(request, strResponse);
        });


    CWebCallbackInterface::GetInstance().RegistControlMethod("VideoTrackPara", [&](std::string request, std::string& strResponse)->int {
        return this->controlVideoTrackPara(request, strResponse);
        });

    //注册订阅回调接口
    CWebCallbackInterface::GetInstance().RegistUpdateMethod("SwitchCallback", [&](std::string request, std::string& strResponse)->int {
        return this->switchCallback(request, strResponse);
        });

    // 注册其他全局数据web接口
    // 主视点
    CWebCallbackInterface::GetInstance().RegistGetMethod(
        "SceneViewPoint",
        [&](std::string strRequest, std::string &strResponse) {
            this->getSceneViewPoint(strRequest, strResponse);

            return;
        }
    );

    CWebCallbackInterface::GetInstance().RegistUpdateMethod(
        "SceneViewPoint",
        [&](std::string strRequest, std::string &strResponse) {
            return this->updateSceneViewPoint(strRequest, strResponse);
        }
    );

    // 模板
    CWebCallbackInterface::GetInstance().RegistGetMethod(
        "ProjectTemplate",
        [&](std::string strRequest, std::string &strResponse) {
            this->getProjectTemplate(strRequest, strResponse);

            return ;
        }
    );

    CWebCallbackInterface::GetInstance().RegistAddMethod(
        "ProjectTemplate",
        [&](std::string strRequest, std::string &strResponse) {
            return this->addProjectTemplate(strRequest, strResponse);
        }
    );

    CWebCallbackInterface::GetInstance().RegistUpdateMethod(
        "ProjectTemplate",
        [&](std::string strRequest, std::string &strResponse) {
            return this->updateProjectTemplate(strRequest, strResponse);
        }
    );

    CWebCallbackInterface::GetInstance().RegistDeleteMethod(
        "ProjectTemplate",
        [&](std::string strRequest, std::string &strResponse) {
            return this->deleteProjectTemplate(strRequest, strResponse);
        }
    );

    //模板通用接口
    CWebCallbackInterface::GetInstance().RegistGetMethod(
        "ProjectTemplateGeneralInterface",
        [&](std::string strRequest, std::string& strResponse) {
            this->ProjectTemplateGeneralInterface(strRequest, strResponse);

            return;
        }
    );

    //场景列表
    CWebCallbackInterface::GetInstance().RegistGetMethod(
        "SceneList",
        [&](std::string strRequest, std::string& strResponse) {
            this->getSceneList(strRequest, strResponse);
            return;
        }
    );

    //切换项目
    CWebCallbackInterface::GetInstance().RegistUpdateMethod(
        "Project",
        [&](std::string strRequest, std::string& strResponse) {
            return this->updateProject(strRequest, strResponse);
        }
    );

    //更新上传json数据到PMS
    CWebCallbackInterface::GetInstance().RegistUpdateMethod("PMS", [&](std::string request, std::string& strResponse)->int {
        return this->updataPmsFormatBuild(request, strResponse);
        });

    //注册透传接口，直接透传到3d
    CWebCallbackInterface::GetInstance().RegistControlMethod("GeneralInterface", [&](std::string request, std::string& strResponse)->int {
        return this->GeneralInterface(request, strResponse);
        });

    //注册event通用接口，直接透传到build sdk

    //注册透传接口，直接透传到3d
    CWebCallbackInterface::GetInstance().RegistControlMethod("EventGeneralInterface", [&](std::string request, std::string& strResponse)->int {
        return this->EventGeneralInterface(request, strResponse);
        });
}

//元素相关接口
void CResourceDataManager::getElement(std::string request, std::string& strRespone)
{
    return DataCore::getElement(request, strRespone);
}

/*
* 
* 
{
    "method": "update",
    "Element": {
        "id": ["e0498830-0870-41bf-abbe-6ca7a52b1051","e0498830-0870-41bf-abbe-6ca7a52b1050"],
        "type": 29,
        "elementData": {
            "_polygonColor": {
                "w": 0.5,
                "x": 0.0,
                "y": 1.0,
                "z": 0.0
            }
        },
    "foreignKey":	[],
    }
}
id、type 前置条件必填，其他为修改参数
*/
/*******************************************************************************
* 函数名称：
* 功能描述：更新元素数据
* 输入参数：
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

int CResourceDataManager::updateElement(std::string request, std::string& strRespone)
{
    return DataCore::updateElement(request, strRespone);
}

int CResourceDataManager::addElement(std::string request, std::string& strRespone)
{
    return DataCore::addElement(request, strRespone);
}
int CResourceDataManager::deleteElement(std::string request, std::string& strRespone)
{
    return DataCore::deleteElement(request, strRespone);
}

/*******************************************************************************
* 函数名称：
* 功能描述：元素控制
* 输入参数：
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

int CResourceDataManager::controlElement(std::string request, std::string& strRespone)
{
    return DataCore::controlElement(request, strRespone);
}

//透传接口 element handle 
int CResourceDataManager::GeneralInterface(std::string request, std::string& strRespone)
{
    return DataCore::GeneralInterface(request, strRespone);
}

//透传接口 event handle 
int CResourceDataManager::EventGeneralInterface(std::string request, std::string& strRespone)
{
    return DataCore::EventGeneralInterface(request, strRespone);
}


/*******************************************************************************
* 函数名称：
* 功能描述：获取元素结构树接口，根据元素guid 获取元素的树形结构
* 输入参数：
* 输出参数：
* 返 回 值：
* 其它说明：
* {
    "method": "get",
    "ElementTree": {
        "guid":"ce0b08af-215f-41c1-8ad1-f22a1a011ec1"
    }
}
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

void CResourceDataManager::getElementTree(std::string request, std::string& strRespone)
{
    return DataCore::getElementTree(request, strRespone);
}

/*******************************************************************************
* 函数名称：
* 功能描述：element一些特殊处理接口，不需要调用3d底层
* 输入参数：
* 输出参数：
* 返 回 值：
* 其它说明：
* 示例
{
    "method": "get",
    "ElementGeneralInterface": {
        "event": "getElementBuildID",
        "data": {
            "guid": "1212121"
        }
    }
}
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

void CResourceDataManager::getElementGeneralInterface(std::string request, std::string& strRespone)
{
    strRespone = "Invalid parameter";
    {
        cJSON* pRoot = cJSON_Parse(request.c_str());
        if (pRoot) {
            std::string strEvent;
            cJSON_LoadFromObject(pRoot, "event", strEvent);

            if (!strEvent.compare("getElementBuildID")) {
                DataCore::getElementGeneralInterface(request, strRespone);
            }
            else if (!strEvent.compare("getElementTree"))
            {
                DataCore::getElementGeneralInterface(request, strRespone);
            }
            else if (!strEvent.compare("open2DWnd"))
            {
                open2DWnd(strRespone);
            }
            else if (!strEvent.compare("close2DWnd"))
            {
                close2DWnd(strRespone);
            }
            else if (!strEvent.compare("frameRate"))
            {
                getViewFrameRate(strRespone);
            }
            else if (!strEvent.compare("setMainViewPoint"))
            {
                setMainViewPointByInterface(strRespone);
            }
            cJSON_Delete(pRoot);
        }
    }
}

/*******************************************************************************
* 函数名称：
* 功能描述：球机追视
* 输入参数：
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/
int CResourceDataManager::controlVideoTrackPara(std::string request, std::string& strRespone)
{
    return DataCore::controlVideoTrackPara(request, strRespone);
}

int CResourceDataManager::switchCallback(std::string request, std::string& strRespone)
{
    return DataCore::switchCallback(request, strRespone);
}

/*******************************************************************************
* 函数名称：
* 功能描述：获取tag列表
* 输入参数：request 没有实际意义
*           strRespone 返回的数据 只返回data数据，web返回在外部拼接
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

void CResourceDataManager::getTagList(std::string request, std::string& strRespone)
{
    DataCore::getTagList(request, strRespone);
}
/*******************************************************************************
* 函数名称：
* 功能描述：根据tag获取场景元素
* 输入参数：
*           {
                "tags":["path","path2"]
            }
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

void CResourceDataManager::getTag(std::string request, std::string& strRespone)
{
    DataCore::getTag(request, strRespone);
}

int CResourceDataManager::updateTag(std::string request, std::string& strRespone)
{
    return DataCore::updateTag(request, strRespone);
}

// 全局数据相关接口
// 主视点
void CResourceDataManager::getSceneViewPoint(std::string strRequest, std::string &strRespone) 
{
    return DataCore::getSceneViewPoint(strRequest, strRespone);
}

int CResourceDataManager::updateSceneViewPoint(std::string strRequest, std::string &strRespone) 
{
    return DataCore::updateSceneViewPoint(strRequest, strRespone);
}

// 模板
void CResourceDataManager::getProjectTemplate(std::string strRequest, std::string &strRespone) 
{
    return DataCore::getProjectTemplate(strRequest, strRespone);
}

int CResourceDataManager::addProjectTemplate(std::string strRequest, std::string &strRespone) 
{
    return DataCore::addProjectTemplate(strRequest, strRespone);
}

int CResourceDataManager::updateProjectTemplate(std::string strRequest, std::string &strRespone) 
{
    return DataCore::updateProjectTemplate(strRequest, strRespone);
}

int CResourceDataManager::deleteProjectTemplate(std::string strRequest, std::string &strRespone) 
{
    return DataCore::deleteProjectTemplate(strRequest, strRespone);
}

void CResourceDataManager::ProjectTemplateGeneralInterface(std::string strRequest, std::string& strRespone)
{
    return DataCore::ProjectTemplateGeneralInterface(strRequest, strRespone);
}

void CResourceDataManager::getSceneList(std::string strRequest, std::string& strRespone)
{
    return DataCore::getSceneList(strRequest, strRespone);
}

/*
*  {
              "projectId": "93be9f13-da47-4212-b796-9528c0ca1cce",
              "sceneId" : "277fa1d4-25c8-4d0f-a5d4-4c332e08fa59" 
           }
*/
int CResourceDataManager::updateProject(std::string strRequest, std::string& strRespone)
{
    //step 1 首先判断是否可以切换。
    //step 2 可以切换，http 拉取json，调用切换接口。然后，重新加载模型。
    if (DataCore::canSwitchScence(strRequest, strRespone)) 
    {
        //解析出项目ID和场景ID
        cJSON* pRoot = cJSON_Parse(strRequest.c_str());
        if (pRoot)
        {
            std::string projectId, sceneId;
            cJSON_LoadFromObject(pRoot, "projectId", projectId);
            cJSON_LoadFromObject(pRoot, "sceneId", sceneId);
            if (!m_strPorjectId.compare(projectId.c_str()))//同一个项目
            {
                //同一个项目不同场景可以切换，但是需要重新加载模型
                if (!sceneId.compare(m_strSenceId.c_str())) {
                    strRespone = "{ \"message:\" \"projectId sceneId is same.\"}";
                    return -1;
                }
                m_strPorjectId = projectId;
                m_strSenceId = sceneId;
                strRespone = "{}";
            }
            else { //不同项目可能可以切换
                if (!sceneId.compare("")) {
                    strRespone = "{ \"message:\" \"sceneId is null\"}";
                    return -1;
                }
                m_strPorjectId = projectId;
                m_strSenceId = sceneId;
            }
        }
    }
    else 
    {
        strRespone = "{ \"message:\" \"projectId sceneId is same.\"}";
        return -1;
    }

    //获取大json
    std::string strPmsJson;
    if (!GetSceneDetailsFormatBuild(strPmsJson))
    {
        if (!DataCore::switchScence(strPmsJson, strRequest, strRespone))
        {
            //重新加载模型
            DataCore::loadModelsTo3DEngine();
            strRespone = "{}";
        }
        else {
            strRespone = "{ \"message:\" \"switchScence error.\"}";
            return -1;
        }
    }
    else {
        strRespone = "{ \"message:\" \"get sence from pms error.\"}";
        return -1;
    }

    return 0;
}

int CResourceDataManager::Start3DView()
{ 
    m_bRunning = true;
    //m_threadView.setPriority(Poco::Thread::PRIO_HIGHEST);
    m_threadView.start(*this);
    return 0;
}

int CResourceDataManager::Stop3DView()
{
    m_bRunning = false;

    Interface::viewSetDone();
    m_threadView.join();
    return 0;
}

int CResourceDataManager::GetTaskIdCurrentScenceInfo()
{
    std::string strPmsIp = Config::CConfig::GetInstance().GetPMSIp();//"192.168.1.244";
    unsigned short nPort = Config::CConfig::GetInstance().GetPMSPort();//7788;
    std::string strAppId = Config::CConfig::GetInstance().GetAppId();
    std::string strToken = Config::CConfig::GetInstance().GetTocken();
    std::string strUrl = "/v2/api/pms/builder/rte/" + strAppId + "/currentscene";
    m_strAppId = strAppId;

    HTTPClientSession session(strPmsIp.c_str(), nPort);
    session.setKeepAlive(true);

    // 创建HTTP请求
    Poco::URI uri(strUrl);
    uri.addQueryParameter("taskId", strAppId);//添加请求参数

    Poco::Net::HTTPRequest request(Poco::Net::HTTPRequest::HTTP_GET, uri.getPathAndQuery());

    request.add("access-token", strToken); //添加请求头
    request.setContentLength(0);
    request.setContentType("application/json");
    session.sendRequest(request);

    HTTPResponse response;
    std::istream& responseStream = session.receiveResponse(response);

    std::ostringstream out_string_stream;
    StreamCopier::copyStream(responseStream, out_string_stream);
    std::string rbody = out_string_stream.str();

    cJSON* pRoot = cJSON_Parse(rbody.c_str());
    bool bError = true;
    std::string strDescp;
    do
    {
        std::string strMessage;
        if (!pRoot)
            break;
        cJSON* pMessage = cJSON_GetObjectItem(pRoot, "message");
        if (pMessage && pMessage->valuestring)
            strMessage = pMessage->valuestring;
        else
            break;
        if (strMessage != "success") {
            strDescp = strMessage;
            break;
        }

        cJSON* pData = cJSON_GetObjectItem(pRoot, "data");
        
        if (!pData)
            break;

        cJSON* pToken = cJSON_GetObjectItem(pData, "access-token");
        cJSON* pSid = cJSON_GetObjectItem(pData, "sid");
        cJSON* pSenceId = cJSON_GetObjectItem(pData, "sceneContentId");

        if (!pToken || !pSid)
            break;

        if (!pToken->valuestring || !pSid->valuestring)
            break;

        m_strAccess_token = pToken->valuestring;
        m_strPorjectId/*m_strSid*/ = pSid->valuestring;
        m_strSenceId = pSenceId->valuestring;
        bError = false;

    } while (0);
    
    if(pRoot)
        cJSON_Delete(pRoot);

    if(bError)
    {
        Poco::Logger::get("RteLogger").error("invalid json error[%s]", strDescp);
        return -1;
    }

	return 0;
}

int CResourceDataManager::GetSceneDetailsFormatBuild(std::string &strDetails)
{
    std::string strPmsIp = Config::CConfig::GetInstance().GetPMSIp();
    unsigned short nPort = Config::CConfig::GetInstance().GetPMSPort();
    std::string strUrl = "/v2/api/pms/builder/scene/" + /*m_strSid*/m_strPorjectId;

    HTTPClientSession session(strPmsIp.c_str(), nPort);
    session.setKeepAlive(true);

    // 创建HTTP请求
    Poco::URI uri(strUrl);
    Poco::Net::HTTPRequest request(Poco::Net::HTTPRequest::HTTP_GET, uri.getPath());

    request.add("access-token", /*m_strAccess_token*/Config::CConfig::GetInstance().GetTocken()); //添加请求头
    request.setContentLength(0);
    request.setContentType("application/json;charset=UTF-8");
    request.setVersion(Poco::Net::HTTPMessage::HTTP_1_1);
    request.setKeepAlive(true);
    session.sendRequest(request);

    HTTPResponse response;
    std::istream& responseStream = session.receiveResponse(response);

    std::ostringstream out_string_stream;
    StreamCopier::copyStream(responseStream, out_string_stream);
    //std::string rbody = out_string_stream.str();
    strDetails = out_string_stream.str();

    Poco::Logger::get("RteLogger").debug("get sence recive:%s", strDetails);

    { //for test
        std::ofstream binFile("pmsdata.bin", std::ios::binary | std::ios::out);
        if (binFile) {
            binFile.write(strDetails.c_str(), strDetails.size());
            binFile.close();
        }
    }

    if (HTTPResponse::HTTPStatus::HTTP_OK != response.getStatus())
    {
        Poco::Logger::get("RteLogger").error("get sence return error %d, %s", (int)response.getStatus(), strDetails);
        return -1;
    }

    return 0;
}

/*******************************************************************************
* 函数名称：
* 功能描述：根据请求参数遍历参数，然后执行web请求
* 输入参数：pContent 请求json指针
*           strRespone 存放web请求返回数据
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

int CResourceDataManager::findFucAndCallMethod(std::string strRequestContent, std::string &strRespone)
{
    cJSON* pRoot = cJSON_Parse(strRequestContent.c_str());
    if (!pRoot)
        return -1;

    cJSON* method = cJSON_GetObjectItem(pRoot, "method");
    int nRet = 0;
    if (method && method->valuestring)
    {
        std::string strKey = method->valuestring;
        if (!strKey.compare("get"))
        {
            //遍历json
            for (cJSON* child = pRoot->child; child != NULL; child = child->next)
            {
                std::string name, request, response;
                name = child->string ? child->string : "";

                if (!name.compare("method"))
                    continue;

                char* pChildContent = cJSON_Print(child);
                if (pChildContent) {
                    request = pChildContent;
                    free(pChildContent);
                    pChildContent = nullptr;
                }

                CWebCallbackInterface::GetInstance().CallGetMethod(name, request, response);

                //找到一个就不处理了，后续可以支持任意个
                strRespone = response;
                break;
                //处理多个时这里需要重新组装respones到strRespone,
            }
        }
        else if (!strKey.compare("update"))
        {
            //遍历json
            for (cJSON* child = pRoot->child; child != NULL; child = child->next)
            {
                std::string name, request, response;
                name = child->string ? child->string : "";
                if (!name.compare("method"))    //过滤 method
                    continue;

                char* pChildContent = cJSON_Print(child);
                if (pChildContent) {
                    request = pChildContent;
                    free(pChildContent);
                    pChildContent = nullptr;
                }

                nRet = CWebCallbackInterface::GetInstance().CallUpdateMethod(name, request, response);
                strRespone = response;
            }
        }
        else if (!strKey.compare("add"))
        {
            //遍历json
            for (cJSON* child = pRoot->child; child != NULL; child = child->next)
            {
                std::string name, request, response;
                name = child->string ? child->string : "";
                if (!name.compare("method"))    //过滤 method
                    continue;

                char* pChildContent = cJSON_Print(child);
                if (pChildContent) {
                    request = pChildContent;
                    free(pChildContent);
                    pChildContent = nullptr;
                }

                nRet = CWebCallbackInterface::GetInstance().CallAddMethod(name, request, response);

                strRespone = response;
            }
        }
        else if (!strKey.compare("delete"))
        {
            //遍历json
            for (cJSON* child = pRoot->child; child != NULL; child = child->next)
            {
                std::string name, request, response;
                name = child->string ? child->string : "";
                if (!name.compare("method"))    //过滤 method
                    continue;

                char* pChildContent = cJSON_Print(child);
                if (pChildContent) {
                    request = pChildContent;
                    free(pChildContent);
                    pChildContent = nullptr;
                }

                nRet = CWebCallbackInterface::GetInstance().CallDeleteMethod(name, request, response);
                strRespone = response;
            }
        }
        else if (!strKey.compare("control"))
        {
            //遍历json
            for (cJSON* child = pRoot->child; child != NULL; child = child->next)
            {
                std::string name, request, response;
                name = child->string ? child->string : "";
                if (!name.compare("method"))    //过滤 method
                    continue;

                char* pChildContent = cJSON_Print(child);
                if (pChildContent) {
                    request = pChildContent;
                    free(pChildContent);
                    pChildContent = nullptr;
                }

                nRet = CWebCallbackInterface::GetInstance().CallControlMethod(name, request, response);
                strRespone = response;
            }
        }
        else
        {
            cJSON_Delete(pRoot);
            return -1;
        }
    }
    else {
        cJSON_Delete(pRoot);
        return -1;
    }

    cJSON_Delete(pRoot);
    return nRet;
}

/*******************************************************************************
* 函数名称：ProcessWebRequst
* 功能描述：处理前端请求统一入口
* 输入参数：strRequestContent 请求消息体
* 输出参数：strRespones web请求返回值
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

int CResourceDataManager::ProcessWebRequst(std::string strRequestContent, std::string &strRespones)
{
    std::string strMessage = "success";
    if (!m_bLoadComplite.load())
    {
        std::string jsonData = R"(
        {
		    "code": 500,
            "message": "wait load complite"
	    }
        )";
        strRespones = jsonData;
        return 0;
    }

    int nCode = findFucAndCallMethod(strRequestContent, strRespones);
    if (nCode)
    {
        strMessage = "Invalid parameter";
    }

    //创建返回json
    cJSON* pRetJson = cJSON_CreateObject();

    Poco::Logger::get("RteLogger").debug("Requst boday %s", strRespones);
    cJSON* pResonesJson = cJSON_Parse(strRespones.c_str());

    if (pResonesJson) {
        cJSON_AddNumberToObject(pRetJson, "code", nCode);
        cJSON_AddItemToObject(pRetJson, "data", pResonesJson);
    }
    else {
        nCode = 500;
        cJSON_AddNumberToObject(pRetJson, "code", nCode);
        strMessage = strRespones;
    }

    cJSON_AddStringToObject(pRetJson, "message", strMessage.c_str());
    char* pOut = cJSON_Print(pRetJson);
    if (pOut)
    {
        strRespones = pOut;
        free(pOut);
    }

    cJSON_Delete(pRetJson);

    return 0;
}

//更新上传json数据到PMS
int CResourceDataManager::updataPmsFormatBuild(std::string request, std::string& strRespone)
{
    std::string sid, strJson, strMessage;

    Poco::Stopwatch watch;
    watch.start();

    int nRet = DataCore::getCurResourceFormatBuild(sid, strJson, strMessage);
    int diff = watch.elapsed();
    Poco::Logger::get("RteLogger").information("getCurResourceFormatBuild use time %d", diff);

    if (!nRet) {
        std::string strPmsIp = Config::CConfig::GetInstance().GetPMSIp();
        unsigned short nPort = Config::CConfig::GetInstance().GetPMSPort();
        std::string strUrl = "/v2/api/pms/builder/scene/" + m_strPorjectId;

        HTTPClientSession session(strPmsIp.c_str(), nPort);
        session.setKeepAlive(true);

        // 创建HTTP请求
        Poco::URI uri(strUrl);
        Poco::Net::HTTPRequest request(Poco::Net::HTTPRequest::HTTP_PUT, uri.getPath());

        request.add("access-token", /*m_strAccess_token*/Config::CConfig::GetInstance().GetTocken()); //添加请求头
        //request.add("Connection", "keep-alive"); //添加请求头
        // request.setChunkedTransferEncoding(true);

        request.setKeepAlive(true);
        request.setContentLength64(strJson.size());
        request.setContentType("application/json;charset=UTF-8");
        request.setVersion(Poco::Net::HTTPMessage::HTTP_1_1);


        std::ostream& os = session.sendRequest(request);
        os << strJson;
        os.flush();

        Poco::Logger::get("RteLogger").debug("update pms send data size: %d", (int)strJson.size());
        Poco::Logger::get("RteLogger").debug("update pms send data: %s", strJson);

        HTTPResponse response;
        std::istream& responseStream = session.receiveResponse(response);

        std::ostringstream out_string_stream;
        StreamCopier::copyStream(responseStream, out_string_stream);
        std::string rbody = out_string_stream.str();

        Poco::Logger::get("RteLogger").debug("update pms recive:%s", rbody);

        if (HTTPResponse::HTTPStatus::HTTP_OK != response.getStatus())
        {
            Poco::Logger::get("RteLogger").error("update pms return error %d", (int)response.getStatus());
            strRespone = rbody;
            nRet = response.getStatus();
        }

        cJSON* pJson = cJSON_Parse(rbody.c_str());
        if (pJson && !nRet) {
            std::string strCode;
            cJSON_LoadFromObject(pJson, "code", strCode);
            cJSON_LoadFromObject(pJson, "message", strRespone);

            if (!strCode.compare(""))
                nRet = -1;
            else
                nRet = atoi(strCode.c_str());

            cJSON_Delete(pJson);
        }
        else {
            strRespone = rbody;
            nRet = -1;
        }
    }
    else {
        strRespone = strMessage;
        nRet = -1;
    }

    //创建返回json
    cJSON* pRetJson = cJSON_CreateObject();
    cJSON_AddStringToObject(pRetJson, "message", strRespone.c_str());

    char* pOut = cJSON_Print(pRetJson);
    if (pOut)
    {
        strRespone = pOut;
        free(pOut);
    }

    cJSON_Delete(pRetJson);

    return nRet;
}

void CResourceDataManager::open2DWnd(std::string& strRespone)
{
    if (m_bSyzInterfaceInit) {
        if (!m_pViewerSlave) {
            m_pViewerSlave = dynamic_cast<osgViewer::Viewer*> (Interface::createViewerRTE2(m_hWnd, 0, 0, m_nWndWidth / 2, m_nWndHeight / 2, 16, false).get());
            m_pViewerSlave->setName("slaveView");

            Interface::initSyzEarth2D(m_pViewerSlave, true);
        }
        else {
            cJSON* pRoot = cJSON_CreateObject();
            cJSON_AddStringToObject(pRoot, "event", "Linkage2D3D");
            cJSON_AddStringToObject(pRoot, "method", "control");

            cJSON* p2DView = cJSON_CreateObject();
            cJSON_AddNumberToObject(p2DView, "x", 0);
            cJSON_AddNumberToObject(p2DView, "y", 0);
            cJSON_AddNumberToObject(p2DView, "width", m_nWndWidth / 2);
            cJSON_AddNumberToObject(p2DView, "height", m_nWndHeight / 2);

            cJSON* pOperate = cJSON_CreateObject();
            cJSON_AddItemToObject(pOperate, "2DView", p2DView);
            cJSON_AddItemToObject(pRoot, "operate", pOperate);

            std::string request;
            char* pOut = cJSON_Print(pRoot);
            if (pOut) {
                request = pOut;
                free(pOut);
            }
            int nRet = Interface::eventHandle(request, strRespone);
            cJSON_Delete(pRoot);
        }

        strRespone = R"(
                        {
		                    "message":"成功"
	                    }
                    )";
    }
    else {
        strRespone = R"(
                        {
		                "message":"初始化未完成，操作失败"
	                    }
                    )";
    }
}

void CResourceDataManager::close2DWnd(std::string& strRespone)
{
    if (m_pViewerSlave)
    {
        std::string request;
        cJSON* pRoot = cJSON_CreateObject();
        cJSON_AddStringToObject(pRoot, "event", "Linkage2D3D");
        cJSON_AddStringToObject(pRoot, "method", "control");

        cJSON* p2DView = cJSON_CreateObject();
        cJSON_AddNumberToObject(p2DView, "x", 0);
        cJSON_AddNumberToObject(p2DView, "y", 0);
        cJSON_AddNumberToObject(p2DView, "width", 1);
        cJSON_AddNumberToObject(p2DView, "height", 1);

        cJSON* pOperate = cJSON_CreateObject();
        cJSON_AddItemToObject(pOperate, "2DView", p2DView);
        cJSON_AddItemToObject(pRoot, "operate", pOperate);

        char *pOut = cJSON_Print(pRoot);
        if (pOut) {
            request = pOut;
            free(pOut);
        }
        int nRet = Interface::eventHandle(request, strRespone);
        cJSON_Delete(pRoot);
    }
    else {
        strRespone = R"(
                        {
		                "message":"窗口未打开，操作失败"
	                    }
                    )";
    }
}

//处理网页鼠标、键盘事件
int CResourceDataManager::notifyWebEvent(const char* recvData)
{
    if (!m_bLoadComplite)
        return 0;

    cJSON* pRoot = cJSON_Parse(recvData);
    if (pRoot) {//键盘事件
        std::string strType;
        cJSON* type = cJSON_GetObjectItem(pRoot, "type");
        if (!type)
            return -1;
        if (!type->valuestring)
            return -1;

        strType = type->valuestring;

        if (!strType.compare("keydown")) {
            int keyCode = -1;
            std::string key;
            cJSON_LoadFromObject(pRoot, "keyCode", keyCode);
            cJSON_LoadFromObject(pRoot, "key", key);

            if (key.size() > 1) //特殊键值
            {
                keyCode |= 0xFF00;
            }
            else {
                keyCode = key[0]; //不知道keyCode，普通字符不起作用，如‘k’。
            }

            if (keyCode > 0) {
                Interface::keyPressed(keyCode);
                Poco::Logger::get("RteLogger").debug("Interface::keyReleased:%d,key:%s\n", keyCode, key);
            }

        }else if (!strType.compare("keyup")) {
            int keyCode = -1;
            std::string key;
            cJSON_LoadFromObject(pRoot, "keyCode", keyCode);
            cJSON_LoadFromObject(pRoot, "key", key);

            if (key.size() > 1) //特殊键值
            {
                keyCode |= 0xFF00;
            }
            else {
                keyCode = key[0]; //不知道keyCode，普通字符不起作用，如‘k’。
            }
            if (keyCode > 0) {
                Interface::keyReleased(keyCode);
                Poco::Logger::get("RteLogger").debug("Interface::keyReleased:%d,key:%s\n", keyCode, key);
            }
        }
        else { //鼠标事件
            stuMouseEvent info = { 0 };
            info.strType = strType;
            if (!info.strType.compare("wheel"))
            {
                cJSON_LoadFromObject(pRoot, "button", info.button);
                cJSON_LoadFromObject(pRoot, "deltaX", info.x);
                cJSON_LoadFromObject(pRoot, "deltaY", info.y);
                cJSON_LoadFromObject(pRoot, "deltaZ", info.z);
            }
            else {
                cJSON_LoadFromObject(pRoot, "button", info.button);
                cJSON_LoadFromObject(pRoot, "clientX", info.x);
                cJSON_LoadFromObject(pRoot, "clientY", info.y);
            }
            /*osgGA::GUIEventAdapter::MouseButtonMask*/int type = osgGA::GUIEventAdapter::LEFT_MOUSE_BUTTON;

            switch (info.button)
            {
            case 0:
                type = osgGA::GUIEventAdapter::LEFT_MOUSE_BUTTON;
                break;
            case 1:
                type = osgGA::GUIEventAdapter::MIDDLE_MOUSE_BUTTON;
                break;
            case 2:
                type = 3;// osgGA::GUIEventAdapter::RIGHT_MOUSE_BUTTON;
                break;
            default:
                break;
            }

            if (info.strType.compare("mousemove")) {
                //printf("type:%s, button:%d, x:%d, y:%d\n", info.strType.c_str(), info.button, float(info.x), float(info.y));
                //Poco::Logger::get("RteLogger").error("type:%s, button:%d, x:%d, y:%d", info.strType, info.button,info.x, info.y);
            }
            if (!info.strType.compare("mouseup"))
            {
                Interface::mouseReleased(float(info.x), float(info.y), type);
            }
            else if (!info.strType.compare("mousedown"))
            {
                Interface::mousePressed(float(info.x), float(info.y), type);
            }
            else if (!info.strType.compare("wheel"))
            {
                Interface::mouseWheel(float(info.y));
            }
            else if (!info.strType.compare("mousemove"))
            {
                Interface::hoverMove(float(info.x), float(info.y));
            }
            else if (!info.strType.compare("dblclick"))
            {
                Interface::mouseDoubleButtonPressed(float(info.x), float(info.y), type);
            }
        }
    }
    return 0;
}

int CResourceDataManager::getViewFrameRate(std::string& strRespone)
{
    cJSON* pJson = cJSON_CreateObject();
    cJSON_AddStringToObject(pJson, "event", "ProjectConfig");
    cJSON_AddStringToObject(pJson, "method", "get");
    cJSON_AddStringToObject(pJson, "frameRate", "");

    std::string request;
    char* pOut = cJSON_Print(pJson);
    if (pOut)
    {
        request = pOut;
        free(pOut);
    }
    cJSON_free(pJson);

    int nRet = Interface::eventHandle(request, strRespone);
    if (nRet)
    {
        Poco::Logger::get("RteLogger").error("ProjectConfig error %d\n %s", nRet, strRespone);
    }
    return nRet;
}

int CResourceDataManager::setMainViewPointByInterface(std::string& strRespone)
{
    return DataCore::setMainViewPointByInterface(strRespone);
}

void CResourceDataManager::redis_data_callback_s(const char* channel, const char* data, void* pUser)
{
    CResourceDataManager* pThis = (CResourceDataManager*)pUser;
    if (pThis)
    {
        pThis->redis_data_callback(channel, data);
    }
}

void CResourceDataManager::redis_data_callback(const char* channel, const char* data)
{
    {
        std::lock_guard<std::mutex> lock(m_mutexRedis);
        if (!strcmp(channel, "LOADPROJECT_COMPLITE")) {
            m_bLoadComplite = strcmp(data, "true") ? false : true;
        }
        else {
            m_redis.publish(channel, data);
        }
    }
    Poco::Logger::get("RteLogger").debug(std::string(data));
}