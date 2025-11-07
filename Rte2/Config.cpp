#include "Config.h"
#include "MarkupSTL.h"

#include <Poco/Path.h>
#include <iostream>
#include <Poco/Logger.h>


namespace Config
{
	CConfig CConfig::s_Config;

	CConfig::CConfig()
	{
	}

	CConfig::~CConfig()
	{
	}

	bool CConfig::Load()
	{
		// 获取当前程序所在的路径
		Poco::Path currentPath = Poco::Path::current();

		// 获取路径的字符串表示
		std::string currentPathStr = currentPath.toString();

		currentPathStr += "config/config.xml";

		Poco::Logger::get("RteLogger").information("*******************************************************************************");
		Poco::Logger::get("RteLogger").information("config path:<%s>", currentPathStr);

		CMarkupSTL xml;
		if (!xml.Load(currentPathStr.c_str()) || !xml.FindElem("Root"))
		{
			return false;
		}
		xml.IntoElem();

		if (xml.FindElem("Local"))
		{
			m_strWebIp = xml.GetAttrib("IP").c_str();
			m_nWebPort = atoi(xml.GetAttrib("Port").c_str());
		}

		if (xml.FindElem("Consul"))
		{
			m_strConsulIp = xml.GetAttrib("IP").c_str();
			m_nConsulPort = atoi(xml.GetAttrib("Port").c_str());
		}

		if (xml.FindElem("PMS"))
		{
			m_strPMSIp = xml.GetAttrib("IP").c_str();
			m_nPMSPort = atoi(xml.GetAttrib("Port").c_str());
		}

		if (xml.FindElem("Redis"))
		{
			m_strRedisIp = xml.GetAttrib("IP").c_str();
			m_nRedisPort = atoi(xml.GetAttrib("Port").c_str());
			m_strRedisAuth = xml.GetAttrib("Auth").c_str();
		}

		if (xml.FindElem("Log"))
		{
			m_bUserConfigLog = atoi(xml.GetAttrib("enable").c_str());
			m_nKeepDays = atoi(xml.GetAttrib("KeepDays").c_str());
			std::string strLevel = xml.GetAttrib("Level");

			if (strLevel == "Error")
				m_nLevel = 0;
			else if (strLevel == "Warning")
				m_nLevel = 1;
			else if (strLevel == "Info")
				m_nLevel = 2;
			else if (strLevel == "Debug")
				m_nLevel = 3;
			else
				m_nLevel = 0;
		}

		xml.OutOfElem();
		Poco::Logger::get("RteLogger").information("*******************************************************************************");

		return true;
	}

	void CConfig::SetLevel(int level) {
		m_nLevel = level;
	}

	unsigned int CConfig::GetLevel()
	{
		return m_nLevel; 
	}
}