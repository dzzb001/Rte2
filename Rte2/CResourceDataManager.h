#pragma once
#include <string>
#include <queue>
#include <atomic>
#include <shared_mutex>

#include <Poco/Thread.h>
#include <Poco/ThreadPool.h>
#include <Poco/Runnable.h>
#include <Poco/Stopwatch.h>

#include <SceneCore/interface/Interface.h>
#include <osgViewer/Viewer>

#include "CRteRedis.h"
#include "CMyCond.h"

/*
*  拆分所有数据，以及左侧树中的所有数据
*/

typedef struct _stuMouseEvent {
	int button;
	int x;
	int y;
	int z;
	std::string strType;
}stuMouseEvent;

typedef struct _stuKeyEvent {
	int keyCode;
	std::string strKey;
	std::string strType;
}stuKeyEvent;

class CResourceDataManager : public Poco::Runnable
{
public:
	CResourceDataManager();
	~CResourceDataManager();

	static CResourceDataManager& GetInstance() { return s_ResourceDataManager; }
	static void redis_data_callback_s(const char* channel, const char* data, void* pUser);
	void redis_data_callback(const char* channel, const char* data);
	int Init(void *hwnd = nullptr);
	int DeInit();
	int InitVac();

	void RegistWebCallback();

	void run();

	void run_normal();

	int Start3DView();
	int Stop3DView();

	//获取token, sid
	int GetTaskIdCurrentScenceInfo();

	//pms 获取资源,获取场景详情
	int GetSceneDetailsFormatBuild(std::string &strDetails);

	//处理前端请求统一接口
	int ProcessWebRequst(std::string strRequestContent, std::string &strRespones);

	//寻找并调用对应的接口
	int findFucAndCallMethod(std::string strRequestContent, std::string& strRespone);

	//获取项目ID
	std::string GetProjectId() { return m_strPorjectId; }
	void test();

	//处理网页鼠标、键盘事件
	int notifyWebEvent(const char* recvData);

	int getViewFrameRate(std::string& strRespone);

	int setMainViewPointByInterface(std::string& strRespone);
public:
	//Tag相关
	void getTagList(std::string request, std::string& strRespone);
	void getTag(std::string request, std::string& strRespone);
	int updateTag(std::string request, std::string& strRespone);

	//元素相关接口
	void getElement(std::string request, std::string& strRespone);
	int addElement(std::string request, std::string& strRespone);
	int updateElement(std::string request, std::string& strRespone);
	int deleteElement(std::string request, std::string& strRespone);
	int controlElement(std::string request, std::string& strRespone);

	//透传接口
	int GeneralInterface(std::string request, std::string& strRespone);

	//event透传接口
	int EventGeneralInterface(std::string request, std::string& strRespone);

	//获取elment 树型结构
	void getElementTree(std::string request, std::string& strRespone);

	//element一些特殊接口
	void getElementGeneralInterface(std::string request, std::string& strRespone);
	
	//独立与元素的控制请求
	int controlVideoTrackPara(std::string request, std::string& strRespone);

	//更新上传json数据到PMS
	int updataPmsFormatBuild(std::string request, std::string& strRespone);

	// 全局数据相关接口

	// 主视点
	void getSceneViewPoint(std::string strRequest, std::string &strRespone);
	int updateSceneViewPoint(std::string strRequest, std::string &strRespone);

	// 模板
	void getProjectTemplate(std::string strRequest, std::string &strRespone);
	int addProjectTemplate(std::string strRequest, std::string &strRespone);
	int updateProjectTemplate(std::string strRequest, std::string &strRespone);
	int deleteProjectTemplate(std::string strRequest, std::string &strRespone);

	//模板通用接口
	void ProjectTemplateGeneralInterface(std::string strRequest, std::string& strRespone);

	//场景列表
	void getSceneList(std::string strRequest, std::string& strRespone);

	//切换项目
	int updateProject(std::string strRequest, std::string& strRespone);

	//设置cpu亲和性
	void SetThreadAffinityfor3D();

	void NotifyCloseCallback() {
		m_condCloseCallback.notify("123");
	}
private:

	//其他接口
	int switchCallback(std::string request, std::string& strRespone);

	void InitRedis();

	void open2DWnd(std::string& strRespone);
	void close2DWnd(std::string& strRespone);
private:
	osg::ref_ptr<osgViewer::View>		m_pViewer = nullptr;
	osg::ref_ptr<osgViewer::View>		m_pViewerSlave = nullptr;

	Poco::Thread                        m_threadView;
	bool								m_bRunning = true;

	CRteRedis							m_redis;
	std::mutex				            m_mutexRedis;

	void* m_hWnd = nullptr;
	unsigned int						m_nWndWidth;
	unsigned int						m_nWndHeight;
	bool								m_bSyzInterfaceInit = false;
	std::atomic<bool>					m_bLoadComplite = false;		//场景加载完成标志
public:
	std::string m_strAccess_token;
	std::string m_strPorjectId;			//项目id
	std::string m_strAppId;				//app id 93_C1
	std::string m_strSenceId;			//sceneContentId, 新场景，新场景1

	//静态实例
	static CResourceDataManager		s_ResourceDataManager;
public:
	//处理rte web接口请求任务
	CMyCond                         m_condCloseCallback;
};

