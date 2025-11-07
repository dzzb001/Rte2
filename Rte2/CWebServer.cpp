#include "CWebServer.h"
#include "Poco/Net/HTTPServer.h"
#include "Poco/Net/HTTPServerParams.h"
#include "Poco/Net/AbstractHTTPRequestHandler.h"
#include "Poco/Net/HTTPRequestHandlerFactory.h"
#include "Poco/Net/HTTPClientSession.h"
#include "Poco/Net/HTTPRequest.h"
#include "Poco/Net/HTTPServerRequest.h"
#include "Poco/Net/HTTPServerRequestImpl.h"
#include "Poco/Net/HTTPResponse.h"
#include "Poco/Net/HTTPServerResponse.h"
#include "Poco/Net/HTTPServerSession.h"
#include "Poco/Net/ServerSocket.h"
#include "Poco/StreamCopier.h"

#include <Poco/Net/NetworkInterface.h>
#include <Poco/Notification.h>
#include <Poco/Net/HTMLForm.h>
#include <Poco/Net/NetException.h>
#include <Poco/Path.h>
//#include <Poco/Stopwatch.h>

#include "Poco/Net/WebSocket.h"

#include <iostream>
#include <sstream>
#include <string>
#include "cJSON.h"
#include "Config.h"

using Poco::Net::HTTPServer;
using Poco::Net::HTTPServerParams;
using Poco::Net::HTTPRequestHandler;
using Poco::Net::AbstractHTTPRequestHandler;
using Poco::Net::HTTPRequestHandlerFactory;
using Poco::Net::HTTPClientSession;
using Poco::Net::HTTPRequest;
using Poco::Net::HTTPServerRequest;
using Poco::Net::HTTPResponse;
using Poco::Net::HTTPServerResponse;
using Poco::Net::HTTPMessage;
using Poco::Net::ServerSocket;
using Poco::StreamCopier;


using Poco::Net::WebSocket;
using Poco::Net::WebSocketException;

using namespace Poco;

#define TASK_QUEUE_SIZE  50             //定义任务队列大小
#define REQUEST_TIME_OUT 10

//是否通过tcpserver Dispatcher线程直接处理 请求接口
#define REQUERY_IMMEDIATE      1

#define CONCURRENCY_COUNT   /*64*/500
#define THREAD_POOL_COUNT   500
static std::string strConsulUrl = "";

static std::string g_xtoken = "";

/*
* web socket 请求处理函数，采用非阻塞方式接收数据。
*/
namespace
{
    class WebSocketRequestHandler : public Poco::Net::HTTPRequestHandler
    {
    public:
        WebSocketRequestHandler(std::size_t bufSize = 1024) : _bufSize(bufSize)
        {
        }

        void handleRequest(HTTPServerRequest& request, HTTPServerResponse& response)
        {
            try
            {
                WebSocket ws(request, response);
                ws.setBlocking(false);  // 将 WebSocket 设置为非阻塞模式
                Poco::Buffer<char> buffer(_bufSize);
                int flags = 0;
                int n = 0;

                do
                {
                    Poco::Timespan timeout(100000);   // 设置超时时间为100毫秒
                    if (ws.poll(timeout, Poco::Net::Socket::SELECT_READ))
                    {
                        n = ws.receiveFrame(buffer.begin(), static_cast<int>(buffer.size()), flags);
                        CResourceDataManager::GetInstance().notifyWebEvent(buffer.begin());
                        ws.sendFrame(buffer.begin(), n, flags);
                    }
                    if ((flags & WebSocket::FRAME_OP_BITMASK) == WebSocket::FRAME_OP_CLOSE)
                        break;

                } while (1);
                Poco::Thread::sleep(1);
            }
            catch (WebSocketException& exc)
            {
                switch (exc.code())
                {
                case WebSocket::WS_ERR_HANDSHAKE_UNSUPPORTED_VERSION:
                    response.set("Sec-WebSocket-Version", WebSocket::WEBSOCKET_VERSION);
                    // fallthrough
                case WebSocket::WS_ERR_NO_HANDSHAKE:
                case WebSocket::WS_ERR_HANDSHAKE_NO_VERSION:
                case WebSocket::WS_ERR_HANDSHAKE_NO_KEY:
                    response.setStatusAndReason(HTTPResponse::HTTP_BAD_REQUEST);
                    response.setContentLength(0);
                    response.send();
                    break;
                }
                printf("receive WebSocketException :%d\n", exc.code());
            }

            printf("websocket handle end\n");
        }

    private:
        std::size_t _bufSize;
    };

    class WebSocketRequestHandlerFactory : public Poco::Net::HTTPRequestHandlerFactory
    {
    public:
        WebSocketRequestHandlerFactory(std::size_t bufSize = 1024) : _bufSize(bufSize)
        {
        }

        Poco::Net::HTTPRequestHandler* createRequestHandler(const HTTPServerRequest& request)
        {
            return new WebSocketRequestHandler(_bufSize);
        }

    private:
        std::size_t _bufSize;
    };
}

/*******************************************************************************
* 函数名称：
* 功能描述：
* 输入参数：m_threadPool 10 最小线程数， 100 最大线程数
*           m_tokenBucket 限流 CONCURRENCY_COUNT 最大处理能力集 10 ms生产一个令牌
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

CWebServer::CWebServer(CResourceDataManager& resource) : m_threadPool(10, THREAD_POOL_COUNT), m_resource(resource), m_tokenBucket(CONCURRENCY_COUNT,/*10*//*5*/2)
{
    g_xtoken = "R3pjY2NDYWxsRHlHemNjMc/704zK1Cw6/Pp6Iz6nCQOPg8EQTm1dmo8DVfl3Qv/w6dfCe0iZtULfADwzj2ozGTZDa4uTbOiSdr5bdjeHCpU0kd7y2EGRzBUjgtQa2GOO53qIRqFEeb/cgvhFvRq5FZJQHaSVMVF7BrOXlKjBxwC09UV6hjizN1NmOMZyxIIU50evM6RR+HdtahZCS2+7UlM5A4nmT5my85P3+n6qv5k=";
}

CWebServer::~CWebServer()
{

}

/*******************************************************************************
* 函数名称：
* 功能描述：判断端口是否被绑定
* 输入参数：
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/
bool isPortInUse(Poco::UInt16 port) {
    Poco::Net::ServerSocket serverSocket;
    try {
        // 尝试绑定到指定的端口
        serverSocket.bind(port);
        // 如果能成功绑定，则端口未被占用
        return false;
    }
    catch (const Poco::Exception& e) {
        // 如果发生异常，则端口已被占用
        std::cerr << "Port " << port << " is in use: " << e.what() << std::endl;
        return true;
    }
}

/*******************************************************************************
* 函数名称：StartServer
* 功能描述：启动webserver
* 输入参数：
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

int CWebServer::StartServer()
{
    int nPort = /*8080*/18888;
    bool bRet = false;
    do
    {
        bRet = isPortInUse(nPort);

        if (!bRet)
            break;
        nPort++;
    } while (bRet);

    Poco::SharedPtr<ServerSocket> pSocket = nullptr;

    try
    {
        pSocket = new ServerSocket(nPort);
        pSocket->setReuseAddress(true);
    }
    catch (const Poco::Exception& e)
    {
        Poco::Logger::get("RteLogger").error("bind port: %d exception %s ", nPort, std::string(e.what()));
    }
    Poco::Logger::get("RteLogger").information("webserver bind port: %d sucess.", nPort);

    try
    {
        //创建工作线程
        m_taskWoker = new RequestTaskWorker(m_queueTask, m_resource);
        m_threadTask.start(m_taskWoker); // 启动任务线程

        // 创建线程池
        Poco::Net::HTTPServerParams* pParams = new Poco::Net::HTTPServerParams();
        pParams->setMaxThreads(500);
        pParams->setKeepAlive(false);
        pParams->setTimeout(30 * 1000 * 1000);
        pParams->setMaxQueued(1000); //设置disptch 任务队列
        pParams->setThreadIdleTime(10); //60 秒 设置线程空闲回收时间
        //pSocket->set
        // 创建HTTP服务器
        m_pHttpServer = new HTTPServer(new RteRequestHandlerFactory(m_tokenBucket, m_queueTask), m_threadPool, *pSocket, pParams);

        // 启动服务器
        m_pHttpServer->start();

        //设置web服务器绑定端口
        Config::CConfig::GetInstance().m_nWebPort = m_pHttpServer->port();

        Poco::Logger::get("RteLogger").information("httpserver start ok");

        // consul 注册
        std::string strConsulIp = Config::CConfig::GetInstance().GetConsulIp();
        unsigned short nPort = Config::CConfig::GetInstance().GetConsulPort();
        std::string strAppId = Config::CConfig::GetInstance().GetAppId();
        RegistConsul(strConsulIp, nPort, strAppId);

        m_hMonitorThread = std::thread(&CWebServer::monitor_thread, this);
    }
    catch (const Poco::Exception& e)
    {
        Poco::Logger::get("RteLogger").warning("StartServer exception %s", std::string(e.what()));
    }

    return 0;
}

int CWebServer::StopServer()
{
    m_bMonitor = false;
    m_hMonitorThread.join();
    //关闭服务，终止当前正在连接的客户端
    m_pHttpServer->stopAll(false); //不等待连接处理完成直接退出
    m_threadPool.joinAll();

    //关闭令牌管理器
    m_tokenBucket.stop();

    //关闭任务线程
    m_taskWoker->stop();
    m_threadTask.join();

    return 0;
}

/*******************************************************************************
* 函数名称：RegistConsul
* 功能描述：向consul服务器注册节点信息
* 输入参数：strIp consul服务器ip
            nPort consul服务器port
            strAppId 客户端唯一ID
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/
int CWebServer::RegistConsul(std::string strIp, unsigned short nPort, std::string strAppId)
{
    strConsulUrl = "/api/syz/" + strAppId + "_heart";
    std::string strLocalIp = Config::CConfig::GetInstance().GetWebIp();

    cJSON* pRoot = cJSON_CreateObject();

    cJSON_AddStringToObject(pRoot, "Address", strLocalIp.c_str());

    cJSON* pCheck = cJSON_CreateObject();
    std::string strUrlHeart = "http://" + strLocalIp + ":" + std::to_string(Config::CConfig::GetInstance().GetWebPort()) + strConsulUrl;
    cJSON_AddStringToObject(pCheck, "http", strUrlHeart.c_str());
    cJSON_AddStringToObject(pCheck, "id", std::string(strAppId + "_heart").c_str());
    cJSON_AddStringToObject(pCheck, "interval", "10s");
    cJSON_AddStringToObject(pCheck, "DeregisterCriticalServiceAfter", "5m");
    cJSON_AddStringToObject(pCheck, "method", "GET");
    cJSON_AddStringToObject(pCheck, "name", std::string(strAppId + "_heart").c_str());
    cJSON_AddStringToObject(pCheck, "timeout", "2s");
    cJSON_AddFalseToObject(pCheck, "tls_skip_verify");
    cJSON_AddItemToObject(pRoot, "Check", pCheck);

    cJSON_AddFalseToObject(pRoot, "EnableTagOverride");
    cJSON_AddStringToObject(pRoot, "ID", strAppId.c_str());

    cJSON* pMeta = cJSON_CreateObject();
    cJSON_AddStringToObject(pMeta, "redis_version", "4.0");
    cJSON_AddItemToObject(pRoot, "Meta", pMeta);

    cJSON_AddStringToObject(pRoot, "Name", std::string(strAppId + "_Name").c_str());
    cJSON_AddNumberToObject(pRoot, "Port", Config::CConfig::GetInstance().GetWebPort());

    cJSON* pArrayTags = cJSON_CreateArray();
    cJSON_AddItemToArray(pArrayTags, cJSON_CreateString("primary"));
    cJSON_AddItemToArray(pArrayTags, cJSON_CreateString("v1"));

    cJSON_AddItemToObject(pRoot, "Tags", pArrayTags);

    cJSON* pWeights = cJSON_CreateObject();
    cJSON_AddNumberToObject(pWeights, "Passing", 10);
    cJSON_AddNumberToObject(pWeights, "Warning", 1);

    cJSON_AddItemToObject(pRoot, "Weights", pWeights);

    char* pOut = cJSON_Print(pRoot);

    cJSON_Delete(pRoot);

    HTTPClientSession session(strIp.c_str(), nPort);
    HTTPRequest request("PUT", REGIST_CONSUL_URL);
    request.setContentLength((int)strlen(pOut));
    request.setContentType("application/json");
    session.sendRequest(request) << pOut;

    Poco::Logger::get("RteLogger").debug("regist consul info:%s", std::string(pOut));
    free(pOut);

    HTTPResponse response;
    std::istream& responseStream = session.receiveResponse(response);

    std::ostringstream out_string_stream;
    StreamCopier::copyStream(responseStream, out_string_stream);
    std::string rbody = out_string_stream.str();
    Poco::Logger::get("RteLogger").debug("regist consul recive:%s", rbody);
    Poco::Logger::get("RteLogger").information("regist consul end");
    return 0;
}

/*******************************************************************************
* 函数名称：
* 功能描述：创建http请求处理
* 输入参数：
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/
Poco::Net::HTTPRequestHandler* RteRequestHandlerFactory::createRequestHandler(const Poco::Net::HTTPServerRequest& request)
{
    /* if (request.getMethod() == "GET" || request.getMethod() == "PUT")
     {
         return nullptr;
     }*/
    if (request.get("Upgrade", "") == "websocket")
    {
        if (request.getURI() == "/websocket/request/")
        {
            // 处理 WebSocket 请求的逻辑
            return new WebSocketRequestHandler();
        }
    }
    else {
        try
        {
            //根据不同的接口创建对应的handler, //注意uri 带参数
            if (request.getURI() == strConsulUrl)
                return new ConsulServerRequestHandler(_tokenBucket._queue);
            else if (request.getURI() == SYZ_REQ_API_URL || request.getURI() == SYZ_REQ_API_URL_)
                return new ApiRequestHandler(_tokenBucket._queue, m_queueTask, REQUEST_TIME_OUT);
            else if (strstr(request.getURI().c_str(), "/web/"))
                return new WebRequestHandler();
            else if (strstr(request.getURI().c_str(), SYZ_RESOURCE_HANDLE))
                return new WebGpuRequestHandler();
            else
                return nullptr;
        }
        catch (const Poco::Exception& e)
        {
            Poco::Logger::get("RteLogger").error("createRequestHandler except %s ", std::string(e.what()));
            return nullptr;
        }
    }
    return nullptr;
}

/*******************************************************************************
* 函数名称：handleRequest 处理http请求
* 功能描述：
* 输入参数：
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

void ConsulServerRequestHandler::handleRequest(Poco::Net::HTTPServerRequest& request, Poco::Net::HTTPServerResponse& response)
{
    //支持跨域
    response.add("Access-Control-Allow-Origin", "*");
    response.add("Access-Control-Allow-Methods", "POST,GET,OPTIONS,DELETE");
    response.add("Access-Control-Max-Age", "3600");
    response.add("Access-Control-Allow-Headers", "x-requested-with,content-type");
    response.add("Access-Control-Allow-Credentials", "true");

    // 尝试从漏桶中获取一个令牌
    Poco::Notification* pTnf = _queue.dequeueNotification();
    if (pTnf)
    {
        //step1 获取请求数据
        std::istream& istr = request.stream();
        std::ostringstream out_string_stream;
        StreamCopier::copyStream(istr, out_string_stream);
        std::string request_body = out_string_stream.str();

        // 执行请求处理操作，将操作放入任务队列中处理。
        // 等待处理反馈进行相应操作。

        response.send();
        //Poco::Logger::get("RteLogger").debug("recv request %s ++++++++++", request_body);
        pTnf->release();
    }
    else
    {
        // 漏桶已满，请求被拒绝
        // 返回限流响应或其他处理逻辑
        response.setContentType("text/plain");
        response.setContentLength(strlen("server is busy."));
        std::istream& istr = request.stream();
        response.send() << "server is busy.";
    }
}


/*******************************************************************************
* 函数名称：
* 功能描述：将请求放到队列中，然后由任务线程处理此请求
* 输入参数：
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

void ApiRequestHandler::handleRequest(Poco::Net::HTTPServerRequest& request, Poco::Net::HTTPServerResponse& response)
{
    //处理鉴权
    bool bAuth = true;
    if (request.has("X-Token")) {
        std::string x_token = request.get("X-Token");
        if (x_token.compare(g_xtoken))
        {
            bAuth = false;
        }
    }
    else {
        bAuth = false;
    }

    bAuth = true;
    if (!bAuth) {
        response.setStatusAndReason(HTTPResponse::HTTP_UNAUTHORIZED);
        response.send();
        return;
    }

    if (REQUERY_IMMEDIATE) //直接处理
    {
        return handleRequestImmediate(request, response);
    }

    //队列处理
    //支持跨域
    response.add("Access-Control-Allow-Origin", "*");
    response.add("Access-Control-Allow-Methods", "POST,GET,OPTIONS,DELETE");
    response.add("Access-Control-Max-Age", "3600");
    response.add("Access-Control-Allow-Headers", "x-requested-with,content-type");
    response.add("Access-Control-Allow-Credentials", "true");

    // 尝试从漏桶中获取一个令牌
    try
    {
        Poco::Notification* pTnf = _queue.dequeueNotification();
        Poco::Logger::get("RteLogger").debug("Token Bucket queue size %d", _queue.size());
        if (pTnf)
        {
            if (_queueTask.size() < TASK_QUEUE_SIZE)
            {
                // 获取request信息
                std::istream& istr = request.stream();
                std::ostringstream out_string_stream;
                StreamCopier::copyStream(istr, out_string_stream);
                Poco::SharedPtr <CTaskResponse> pResponse = new CTaskResponse;

                pResponse->m_strRequestUri = request.getURI();
                pResponse->m_strRequestContent = out_string_stream.str();
                pResponse->m_nTimeOut = m_timeout;

                //请求数据放入任务队列
                _queueTask.enqueueNotification(new RequestNotification(pResponse));
                if (!pResponse->m_event.tryWait(m_timeout * 1000))
                {
                    //处理超时
                    response.setStatusAndReason(HTTPResponse::HTTP_REQUEST_TIMEOUT);
                    response.send();

                    Poco::Logger::get("RteLogger").debug("[%s] request timeout", request.getURI());
                    pTnf->release();
                    return;
                }
                //处理正常逻辑
                std::string strRet = pResponse->GetResponse();
                Poco::Logger::get("RteLogger").debug("task queue ret %s", strRet);

                response.send() << strRet;
                pTnf->release();
            }
            else
            {
                // 队列已满，返回限流信息
                response.setStatusAndReason(HTTPResponse::HTTP_SERVICE_UNAVAILABLE);
                response.send();
                pTnf->release();
            }
        }
        else
        {
            // 漏桶已满，请求被拒绝
            // 返回限流响应或其他处理逻辑
            response.setStatusAndReason(HTTPResponse::HTTP_SERVICE_UNAVAILABLE);
            Poco::Logger::get("RteLogger").warning("task queue is busy");
            response.send();
        }
    }
    catch (const Poco::Exception& e)
    {
        Poco::Logger::get("RteLogger").debug("handleRequest except %s ", std::string(e.what()));
    }
}

void RequestTaskWorker::run()
{
    while (!m_bStop)
    {
        break; //限制版本不需要从队列中获取，逐一处理请求，直接有httpserver线程处理，所以线程直接退出。
        // 从队列中获取请求
        RequestNotification* pNotification = static_cast<RequestNotification*>(m_queue.waitDequeueNotification());
        Poco::Logger::get("RteLogger").debug("task queue size %d", m_queue.size());
        if (pNotification)
        {
            Poco::Timestamp end;
            Poco::Timestamp::TimeDiff elapsedTime = end - pNotification->m_pRespones->m_startTime;

            if (elapsedTime / (1000 * 1000) > pNotification->m_pRespones->m_nTimeOut) {
                Poco::Logger::get("RteLogger").debug("task timeout [%d] %s", elapsedTime / (1000 * 1000), pNotification->m_pRespones->m_strRequestContent);
                pNotification->m_pRespones->m_event.set();
                pNotification->release();
                continue;
            }
            std::cout << "Elapsed time in microseconds: " << elapsedTime << std::endl;
            try
            {
                //真正实现接口调用的方法在resource中处理
                m_resource.ProcessWebRequst(pNotification->m_pRespones->m_strRequestContent, pNotification->m_pRespones->m_strResponse);
                pNotification->m_pRespones->m_event.set();
                pNotification->release();
            }
            catch (const Poco::Exception& e)
            {
                Poco::Logger::get("RteLogger").debug("task worker except %s ", std::string(e.what()));
            }
        }
    }

    // 清空队列中的请求
    m_queue.clear();
}


/*******************************************************************************
* 函数名称：
* 功能描述：当前请求线程中处理请求。
* 输入参数：
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/

void ApiRequestHandler::handleRequestImmediate(Poco::Net::HTTPServerRequest& request, Poco::Net::HTTPServerResponse& response)
{
    //支持跨域
    response.add("Access-Control-Allow-Origin", "*");
    response.add("Access-Control-Allow-Methods", "POST,GET,OPTIONS,DELETE");
    response.add("Access-Control-Max-Age", "3600");
    response.add("Access-Control-Allow-Headers", "x-requested-with,content-type");
    response.add("Access-Control-Allow-Credentials", "true");

#if 0
    // 尝试从漏桶中获取一个令牌
    try
    {
        Poco::Notification* pTnf = _queue.dequeueNotification();
        Poco::Logger::get("RteLogger").debug("Token Bucket queue size %d", _queue.size());
        if (pTnf)
        {
            // 获取request信息
            std::istream& istr = request.stream();
            std::ostringstream out_string_stream;
            StreamCopier::copyStream(istr, out_string_stream);
            std::string strRequestContent = out_string_stream.str();
            std::string strResponse;

            //真正实现接口调用的方法在resource中处理
            CResourceDataManager::GetInstance().ProcessWebRequst(strRequestContent, strResponse);

            //处理正常逻辑
            std::string strRet = strResponse;
            Poco::Logger::get("RteLogger").debug("task queue ret %s", strRet);

            response.send() << strRet;
            pTnf->release();
        }
        else
        {
            // 漏桶已满，请求被拒绝
            // 返回限流响应或其他处理逻辑
            response.setStatusAndReason(HTTPResponse::HTTP_INTERNAL_SERVER_ERROR);
            Poco::Logger::get("RteLogger").warning("task queue is busy");
            response.send();
        }
    }
    catch (const Poco::Exception& e)
    {
        Poco::Logger::get("RteLogger").debug("handleRequest except %s ", std::string(e.what()));

        response.setStatusAndReason(HTTPResponse::HTTP_INTERNAL_SERVER_ERROR);
        response.send();
    }
#else
    //去掉令牌限制
    // 获取request信息
    std::istream& istr = request.stream();
    std::ostringstream out_string_stream;
    StreamCopier::copyStream(istr, out_string_stream);
    std::string strRequestContent = out_string_stream.str();
    std::string strResponse;

    //真正实现接口调用的方法在resource中处理
    CResourceDataManager::GetInstance().ProcessWebRequst(strRequestContent, strResponse);

    //处理正常逻辑
    std::string strRet = strResponse;
    Poco::Logger::get("RteLogger").debug("task queue ret %s", strRet);

    response.send() << strRet;
#endif
}

void WebRequestHandler::handleRequest(Poco::Net::HTTPServerRequest& request, Poco::Net::HTTPServerResponse& response)
{
    response.setStatus(HTTPResponse::HTTP_OK);
    // 设置跨域响应头
    response.add("Access-Control-Allow-Origin", "*");
    response.add("Access-Control-Allow-Methods", "POST,GET,OPTIONS,DELETE");
    response.add("Access-Control-Max-Age", "3600");
    response.add("Access-Control-Allow-Headers", "x-requested-with,content-type");
    response.add("Access-Control-Allow-Credentials", "true");

    // 读取本地页面内容
    std::string strPath = request.getURI();
    strPath = strPath.substr(1);
    std::ifstream file(strPath.c_str(), std::ios::in | std::ios::binary);
    if (file.is_open()) {
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>()); // istreambuf_iterator 比 istream_iterator 快很多
        file.close();

        // 设置响应内容类型
        if (strPath.find(".html") != std::string::npos) {
            response.set("Content-Type", "text/html");
        }
        else if (strPath.find(".js") != std::string::npos) {
            response.set("Content-Type", "application/javascript");
        }
        else if (strPath.find(".css") != std::string::npos) {
            response.set("Content-Type", "text/css");
        }
        else if (strPath.find(".ico") != std::string::npos) {
            response.set("Content-Type", "image/x-icon");
        }
        else {
            response.set("Content-Type", "image/png");
        }

        response.setContentLength(content.length());
        std::ostream& os = response.send();
        os << content;
    }
    else {
        std::cerr << "Failed to open file" << std::endl;
    }
}

void WebGpuRequestHandler::handleRequest(Poco::Net::HTTPServerRequest& request, Poco::Net::HTTPServerResponse& response)
{
  /*  response.setStatus(HTTPResponse::HTTP_OK);
    std::ostream& os = response.send();
    os << CResourceDataManager::GetInstance().getWndHandle().c_str();*/
}
