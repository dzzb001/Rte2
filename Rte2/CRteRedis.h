#pragma once
#include <iostream>
#include <Poco/Runnable.h>
#include <Poco/Thread.h>
#include <mutex>
#include <vector>
#include <hiredis/hiredis.h>
#include <map>
#include <condition_variable>

#ifdef _WIN32
#ifndef CALLBACK
#define CALLBACK __stdcall
#endif
#else
#define CALLBACK 
#endif // _WIN32

//回调中业务操作避免长时间占用，否则影响其他回调使用
typedef void (CALLBACK *SubdescribeCallback)(const char* ch, const char* message, void* context);

class CRteRedis : public Poco::Runnable
{
public:
	CRteRedis();
	~CRteRedis();

	int connect(std::string strHost, unsigned short nPort,std::string strAUTH="");
	int disconnect();
	int reconnect();
	int create_publish_context();
	int create_subscribe_context();

	void run();
	bool publish(std::string channel, std::string message, bool bEncode = true);
	bool subscribe(std::vector<std::string>  vecChannel);
	bool unsubscribe();

	void setMessageCallback(SubdescribeCallback callback, void* pContext);

	void HeartbeatThread();
private:
	redisContext*	m_publish_context;
	std::mutex		m_mutexPublish;
	redisContext*	m_subscribe_context;
	std::mutex		m_mutexSubscribe;

	bool			m_bSubscribe;
	Poco::Thread	m_recvThread;
	bool			m_bRun;
	std::string     m_strCmdSubscribe;//订阅命令字符串

	bool			m_bRunHeartbeat;
	std::thread     m_HeartbeatThread;

	std::string     m_strIp;
	unsigned short  m_nPort;
	std::string		m_strAuth;

	//保存订阅回调函数指针
	SubdescribeCallback	m_messageCallback;
	void* m_pContex;
	std::mutex m_mutexCallback;
};
