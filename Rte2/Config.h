#pragma once
#include <string>
namespace Config
{
	typedef struct _my_Rect {
		int    left;
		int    top;
		int    right;
		int    bottom;
	} mRECT, * mPRECT;

	class CConfig
	{
		public:
			CConfig();
			~CConfig();

			//加载配置
			bool Load();
			static CConfig& GetInstance() { return s_Config; }

			void SetToken(std::string token) { m_strTocken = token; }
			void SetAppId(std::string id) { m_strAppId = id; }

			std::string GetWebIp() { return m_strWebIp; }
			unsigned short GetWebPort() { return m_nWebPort; }

			void SetWebIp(std::string ip) { m_strWebIp = ip; }
			void SetWebPort(unsigned int port) { m_nWebPort = port; }

			std::string GetConsulIp() { return m_strConsulIp; }
			unsigned short GetConsulPort() { return m_nConsulPort; }

			void SetConsulIp(std::string ip) { m_strConsulIp = ip; }
			void SetConsulPort(unsigned int port) { m_nConsulPort = port; }

			std::string GetPMSIp() { return m_strPMSIp; }
			unsigned short GetPMSPort() { return m_nPMSPort; }

			void SetPMSIp(std::string ip) { m_strPMSIp = ip; }
			void SetPMSPort(unsigned int port) { m_nPMSPort = port; }

			std::string GetRedisIp() { return m_strRedisIp; }
			std::string GetRedisAuth() { return m_strRedisAuth; }
			unsigned short GetRedisPort() { return m_nRedisPort; }

			void SetRedisIp(std::string ip) { m_strRedisIp = ip; }
			void SetRedisPort(unsigned int port) { m_nRedisPort = port; }
			void SetRedisAuth(std::string auth) { m_strRedisAuth = auth; }

			void SetKeepDays(int days) { m_nKeepDays = days; }
			void SetLevel(int level);
			unsigned int GetKeepDays() { return m_nKeepDays; }
			unsigned int GetLevel();

			std::string GetAppId() { return m_strAppId; }
			std::string GetTocken() { return m_strTocken; }

			void SetVacIp(std::string ip) { m_strVacIp = ip; }
			void SetVacPort(unsigned int port) { m_nVacPort = port; }
			void SetVacEnable(bool bEnable) { m_bEnableVac = bEnable; }

			std::string GetVacIp() { return m_strVacIp; }
			unsigned short GetVacPort() { return m_nVacPort; }
			bool GetVacEnable() { return m_bEnableVac; }

			void GetRect(mRECT& rect) { rect = m_rect; }

			void SetAuInfo(std::string strIp, int nPort) { m_strAuIp = strIp; m_nAuPort = nPort; }
			void GetAuInfo(std::string& strIp, int& nPort) { strIp = m_strAuIp; nPort = m_nAuPort;}

			void SetLogServerInfo(std::string strIp, int nPort) { m_strLogServerIP = strIp; m_nLogServerPort = nPort; }
			void GetLogServerInfo(std::string& strIp, int& nPort) { strIp = m_strLogServerIP; nPort = m_nLogServerPort; }

			int GetSecenMode() { return m_eSceneMode; }

			void SetResourceInfo(std::string strIp, int nPort) { m_strResourceIp = strIp; m_nResourcePort = nPort; }
			void GetResourceInfo(std::string& strIp, int& nPort) { strIp = m_strResourceIp; nPort = m_nResourcePort; }

			bool GetLogLocalEnable() { return m_bUserConfigLog; }

			void SetOpenVerse(bool bVerse) { m_bVerse = bVerse; }

		public:
			//从程序入口传参获取
			std::string m_strAppId;
			std::string m_strTocken;

			//rte web 服务器ip
			std::string m_strWebIp;

			//rte web 服务器port
			unsigned short m_nWebPort;

			//consul 服务器ip
			std::string m_strConsulIp;

			//consul 服务器port
			unsigned short m_nConsulPort;

			//PMS 服务器ip
			std::string m_strPMSIp;

			//PMS 服务器port
			unsigned short m_nPMSPort;

			//Redis 服务器ip
			std::string m_strRedisIp;

			//Redis 服务器port
			unsigned short m_nRedisPort;

			//Redis 服务器 密码
			std::string m_strRedisAuth;

			std::string m_strVacIp;
			unsigned short m_nVacPort;

			//是否使用vac
			bool m_bEnableVac;

			//资源服务器ip
			std::string m_strResourceIp;

			//资源服务器port
			unsigned short m_nResourcePort;

			//是否强制使用配置文件配置
			bool m_bUserConfigLog = false;
			//日志输出等级
			unsigned int m_nLevel;

			//日志保存期限
			unsigned int m_nKeepDays;

			mRECT		m_rect;

			//鉴权服务器ip
			std::string m_strAuIp = "";

			//鉴权服务器port
			unsigned short m_nAuPort = 0;

			//dump服务器
			std::string m_strLogServerIP = "127.0.0.1";
			unsigned short m_nLogServerPort = 8600;

			//3d 渲染窗口
			void*		m_hWnd = nullptr;

			//3d 运行模式
			int			m_eSceneMode = 1;

			bool		m_bVerse = true;

			//静态实例
			static CConfig s_Config;
	};
}
