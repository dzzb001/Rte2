#pragma once
#include <string>
#include <map>
#include <functional>

namespace RTE {
	class CWebCallbackInterface
	{
	public:
		CWebCallbackInterface() {};
		~CWebCallbackInterface() {};

		static CWebCallbackInterface& GetInstance() { return s_WebInterface; }

	public:
        //×¢²ágetº¯Êý
		void RegistGetMethod(std::string key, std::function<void(std::string, std::string&)> func);
		void CallGetMethod(std::string key, std::string request, std::string& strResponse);

        //×¢²áupdateº¯Êý
		void RegistUpdateMethod(std::string key, std::function<int(std::string, std::string&)> func);
		int CallUpdateMethod(std::string key, std::string request, std::string& strResponse);

        //×¢²ádeleteº¯Êý
        void RegistDeleteMethod(std::string key, std::function<int(std::string, std::string&)> func);
        int CallDeleteMethod(std::string key, std::string request, std::string& strResponse);

        //×¢²áadd º¯Êý
        void RegistAddMethod(std::string key, std::function<int(std::string, std::string&)> func);
        int CallAddMethod(std::string key, std::string request, std::string& strResponse);

        //×¢²ácontrol º¯Êý
        void RegistControlMethod(std::string key, std::function<int(std::string, std::string&)> func);
        int CallControlMethod(std::string key, std::string request, std::string& strResponse);

	private:
		std::map<std::string, std::function<void(std::string, std::string&)>> m_getMethodMap;
		std::map<std::string, std::function<int(std::string, std::string&)>> m_updateMethodMap;
        std::map<std::string, std::function<int(std::string, std::string&)>> m_deleteMethodMap;
        std::map<std::string, std::function<int(std::string, std::string&)>> m_addMethodMap;
        std::map<std::string, std::function<int(std::string, std::string&)>> m_controlMethodMap;

		static CWebCallbackInterface s_WebInterface;
	};

}