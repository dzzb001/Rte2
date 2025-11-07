#include "RteBase.h"


namespace RTE
{
	CWebCallbackInterface CWebCallbackInterface::s_WebInterface;


	/*******************************************************************************
	* 函数名称：
	* 功能描述：注册web get接口处理函数，方法名对应json请求的请求字段名
	* 输入参数：
	* 输出参数：
	* 返 回 值：
	* 其它说明：
	* 修改日期		修改人			修改内容
	* ------------------------------------------------------------------------------
	* @@Today		张斌	      	创建
	*******************************************************************************/

	void CWebCallbackInterface::RegistGetMethod(std::string key, std::function<void(std::string, std::string&)> func) {
		m_getMethodMap[key] = func;
	}

	void CWebCallbackInterface::CallGetMethod(std::string key, std::string request, std::string& strResponse) {
		if (m_getMethodMap.count(key) > 0) {
			auto& func = m_getMethodMap[key];
			func(request, strResponse);
		}
		else {
			strResponse = "Invalid key: " + key;
		}
	}

	/*******************************************************************************
	* 函数名称：
	* 功能描述：注册web update接口处理函数，方法名对应json请求的请求字段名
	* 输入参数：
	* 输出参数：
	* 返 回 值：
	* 其它说明：
	* 修改日期		修改人			修改内容
	* ------------------------------------------------------------------------------
	* @@Today		张斌	      	创建
	*******************************************************************************/
	void CWebCallbackInterface::RegistUpdateMethod(std::string key, std::function<int(std::string, std::string&)> func)
	{
		m_updateMethodMap[key] = func;
	}

	int CWebCallbackInterface::CallUpdateMethod(std::string key, std::string request, std::string& strResponse)
	{
		if (m_updateMethodMap.count(key) > 0) {
			auto& func = m_updateMethodMap[key];
			return func(request, strResponse);
		}
		else {
			strResponse = "Invalid key: " + key;
			return -1;
		}
	}

	//注册delete函数
	void CWebCallbackInterface::RegistDeleteMethod(std::string key, std::function<int(std::string, std::string&)> func)
	{
		m_deleteMethodMap[key] = func;
	}

	int CWebCallbackInterface::CallDeleteMethod(std::string key, std::string request, std::string& strResponse)
	{
		if (m_deleteMethodMap.count(key) > 0) {
			auto& func = m_deleteMethodMap[key];
			return func(request, strResponse);
		}
		else {
			strResponse = "Invalid key: " + key;
			return -1;
		}
	}

	//注册add函数
	void CWebCallbackInterface::RegistAddMethod(std::string key, std::function<int(std::string, std::string&)> func)
	{
		m_addMethodMap[key] = func;
	}

	int CWebCallbackInterface::CallAddMethod(std::string key, std::string request, std::string& strResponse)
	{
		if (m_addMethodMap.count(key) > 0) {
			auto& func = m_addMethodMap[key];
			return func(request, strResponse);
		}
		else {
			strResponse = "Invalid key: " + key;
			return -1;
		}
	}

	//注册control函数
	void CWebCallbackInterface::RegistControlMethod(std::string key, std::function<int(std::string, std::string&)> func)
	{
		m_controlMethodMap[key] = func;
	}

	int CWebCallbackInterface::CallControlMethod(std::string key, std::string request, std::string& strResponse)
	{
		if (m_controlMethodMap.count(key) > 0) {
			auto& func = m_controlMethodMap[key];
			return func(request, strResponse);
		}
		else {
			strResponse = "Invalid key: " + key;
			return -1;
		}
	}
}