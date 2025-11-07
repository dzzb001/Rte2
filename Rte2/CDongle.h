#pragma once

#include "jiami/cdongle_auth_mgr.h"
#include "CResourceDataManager.h"

//enum EM_EEC
//{
//	EEC_DongleAuthDb = 300, // 数据库错误
//	EEC_DongleAuthNotAppid = 301, //没有appid数据
//	EEC_DongLeAuthLoadDefaultProject = 302, //默认项目错误
//	EEC_DongleAuthNotfindDeviceOnlineServer = 304, //没有发现加密狗和在线服务
//	EEC_DongleAuthExpireTimestamp = 305, //时间过期
//	EEC_DongleAuthNotStartTimestamp = 306, //没有到开始授权时间
//	EEC_DongleAuthServiceModifyComputerTime = 307, //修改了Dongle狗计算机的时间
//	EEC_DongleAuthNotfindPOItag = 308, //Dongle not find POI tag 
//	EEC_DongleAuthNotfindtag = 309, //Dongle not find   tag 
//	EEC_DongleAuthNotfindCameraChannel = 310, //Dongle not find cameraChannel
//	EEC_DongleAuthNotfindTagString = 311, // Dongle not find Tag String //{"POI_tag":60,"tag":1,"cameraChannel":6}
//	EEC_DongleAuthcameraChannel = 312, //融合视频路数超过了
//	EEC_DongleAuthPoiTagCameraCount = 313, //POI的tag监控相机路数超过了
//	EEC_DongleAuthConfigTable = 314, // 配置格式错误
//	EEC_DongleAuthNotData = 315, //加密狗中没有数据
//	EEC_DongleAuthServerTimstamp = 316, //在服务验证错误
//	EEC_DongleAuthProductType = 317, //加密狗中没有该产品类型
//	EEC_DongleAuthNotFindVideoTracking = 318, // not find   'VideoTracking' 字段
//	EEC_DongleAuthNotFindNode = 319, // not find 'node'  容器的个数字段
//	EEC_DongleAuthVideoTracking = 320, // 视频 'VideoTracking' 
//	EEC_DongleAuthNotConnect = 321, //没有连接上服务
//	EEC_DongleAuthComputerError = 322 //机器码错误
//};

namespace RTE_AUTH {
	class CDongle
	{
	public:
		CDongle();
		~CDongle();

		static CDongle& GetInstance() { return s_Dongle; }

		void Init(const char* ip, unsigned int nPort);
		void deInit();
		int getState() { return m_nState; }
		void setResourceManager(CResourceDataManager* p) { m_ResourceManager = p; }
		static uint32_t set_rte_info_callback_s(struct RteInfo& rte_info);
		static void set_rte_info_result_callback_s(uint32_t, const char*);
	public:
		CResourceDataManager* m_ResourceManager;
		cdongle_auth_mgr	  m_auth;
		int					  m_nState;

		//静态实例
		static CDongle			s_Dongle;
	};
}
