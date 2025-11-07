#pragma once
/*
* rte2 http server,支持websocket
*/
#include <Poco/Net/HTTPRequestHandlerFactory.h>
#include <Poco/Net/HTTPRequestHandler.h>
#include <Poco/Net/HTTPServer.h>
#include <Poco/Net/ServerSocket.h>
#include <Poco/ThreadPool.h>
#include <Poco/Runnable.h>
#include "Poco/AutoPtr.h"
#include <Poco/Stopwatch.h>
#include <Poco/NotificationQueue.h>
#include <Poco/RunnableAdapter.h>
#include <Poco/Thread.h>
#include <Poco/Logger.h>
#include <Poco/Event.h>
#include <fstream>

#include "CResourceDataManager.h"

#define REGIST_CONSUL_URL               "/v1/agent/service/register?replace-existing-checks-true"
#define SYZ_REQ_API_URL                 "/api/syz/"
#define SYZ_REQ_API_URL_                "/api/syz"

//获取rte 3d渲染句柄
#define SYZ_RESOURCE_HANDLE             "/getHandle"

using namespace Poco::Net;
using namespace Poco;

//漏桶算法实现限流
class TokenBucket : public Poco::Runnable
{
public:
    TokenBucket(int capacity, int rate) : _capacity(capacity), _rate(rate)
    {
        _thread.start(*this);
    }

    ~TokenBucket()
    {
        _thread.join();
    }
     
    void run()
    {
        while (!_stop)
        {
            // 每隔一定时间往漏桶中添加一个令牌
            if (_queue.size() < _capacity)
            {
                _queue.enqueueNotification(new Poco::Notification());
            }
            Poco::Thread::sleep(_rate);
        }
        _queue.clear();
    }

    void stop()
    {
        _stop = true;
        _queue.wakeUpAll();
    }

private:
    int _capacity;
    int _rate;
    bool _stop = false;
    Poco::Thread _thread;

public:
    //poco 消息队列是线程安全的
    Poco::NotificationQueue _queue; // 这个消息队列是控制流量的
};


class RteRequestHandlerFactory : public Poco::Net::HTTPRequestHandlerFactory
{
public:
    RteRequestHandlerFactory(TokenBucket& _token,Poco::NotificationQueue& queue) : _tokenBucket(_token),m_queueTask(queue), m_timeout(5)
    {
    }

    Poco::Net::HTTPRequestHandler* createRequestHandler(const Poco::Net::HTTPServerRequest& request);

    ~RteRequestHandlerFactory()
    {
    }

private:
    TokenBucket& _tokenBucket;  //令牌管理器

    Poco::NotificationQueue& m_queueTask;   //控制web请求的消息队列，这样达到在一个线程里串行处理每一个请求。外部创建
    int m_timeout;                          //请求超时处理
};


//请求资源，资源处理结果存储类
class CTaskResponse
{
public:
    CTaskResponse() {
        m_nTimeOut = 0;
        std::cout << "CTaskResponse()" << std::endl;
    };
    ~CTaskResponse() {
        std::cout << "~CTaskResponse()" << std::endl;
    };

    std::string GetResponse() { return m_strResponse; }
public:
    Event       m_event;
    std::string m_strResponse;
    std::string m_strRequestUri;
    std::string m_strRequestContent;
    std::map<std::string, std::string> m_mapParams;
    Poco::Timestamp                    m_startTime;
    long long                          m_nTimeOut;
};

//请求消息类
class RequestNotification : public Notification
{
public:
    RequestNotification(Poco::SharedPtr <CTaskResponse> response)
        : m_pRespones(response)
    {
    }
public:
    Poco::SharedPtr <CTaskResponse> m_pRespones;
private:
};

//处理请求线程
class RequestTaskWorker : public Poco::Runnable
{
public:
    RequestTaskWorker(Poco::NotificationQueue& queue, CResourceDataManager& resource) : m_queue(queue), m_bStop(false), m_resource(resource)
    {
    }

    void run();
    void stop()
    {
        m_bStop = true;
        m_queue.wakeUpAll();
    }

private:
    Poco::NotificationQueue& m_queue;
    bool                     m_bStop;
    CResourceDataManager& m_resource;
};


class CWebServer
{
public:
    explicit CWebServer(CResourceDataManager & resource);
	~CWebServer();

public:
	int StartServer();
	int StopServer();
	//向consul注册
    int RegistConsul(std::string strIp, unsigned short nPort, std::string strAppId);
    std::thread m_hMonitorThread;
    void monitor_thread()
    {
        while (m_bMonitor)
        {
            // 获取空闲线程数
            int idleThreads = m_threadPool.available();
            std::cout << "当前空闲线程数: " << idleThreads << std::endl;
            idleThreads = m_threadPool.used();
            std::cout << "当前使用线程数: " << idleThreads << std::endl;
            idleThreads = m_threadPool.capacity();
            std::cout << "capacity数: " << idleThreads << std::endl;
            idleThreads = m_threadPool.allocated();
            std::cout << "allocated数: " << idleThreads << std::endl;
            Poco::Thread::sleep(1000);

            if(m_threadPool.available()>20)
                m_threadPool.collect();
        }
    }
protected:
	//服务器线程池
    Poco::ThreadPool                m_threadPool;
	
	//http server
	Poco::SharedPtr<HTTPServer>		m_pHttpServer;


    Poco::SharedPtr<RequestTaskWorker>  m_taskWoker; // requset response b
    Poco::Thread                        m_threadTask;
    Poco::NotificationQueue             m_queueTask; // 消息队列是控制web请求任务

    TokenBucket                         m_tokenBucket;//令牌管理器
    bool                            m_bMonitor = true;

    //初始化web处理函数
    void RegistWebCallback() {};
private:
    //引用场景资源
    CResourceDataManager& m_resource;
};

//处理consul服务器发送的心跳
class ConsulServerRequestHandler : public Poco::Net::HTTPRequestHandler
{
public:
    explicit ConsulServerRequestHandler(Poco::NotificationQueue& queue) : _queue(queue)    {}
    void handleRequest(Poco::Net::HTTPServerRequest& request, Poco::Net::HTTPServerResponse& response);
private:
    Poco::NotificationQueue& _queue;
};

class ApiRequestHandler : public Poco::Net::HTTPRequestHandler
{
public:
    ApiRequestHandler(Poco::NotificationQueue& queue, Poco::NotificationQueue& queueTask, int timeout) : _queue(queue), _queueTask(queueTask), m_timeout(timeout){}
    
    //放入队列，在线程中处理。
    void handleRequest(Poco::Net::HTTPServerRequest& request, Poco::Net::HTTPServerResponse& response);

    //直接处理web请求不放入队列，在线程中处理。
    void handleRequestImmediate(Poco::Net::HTTPServerRequest& request, Poco::Net::HTTPServerResponse& response);
private:
    Poco::NotificationQueue& _queue;        //令牌队列
    Poco::NotificationQueue& _queueTask;    //任务队列
    int m_timeout;

};

//处理 web host请求
class WebRequestHandler : public HTTPRequestHandler {
public:
    virtual void handleRequest(HTTPServerRequest& req, HTTPServerResponse& resp);
};

//处理 webgpu 请求，返回渲染句柄
class WebGpuRequestHandler : public HTTPRequestHandler {
public:
    virtual void handleRequest(HTTPServerRequest& req, HTTPServerResponse& resp);
};
