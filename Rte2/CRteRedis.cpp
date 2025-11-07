#include "CRteRedis.h"
#include <Poco/Logger.h>
#include <hiredis/hiredis.h>
#include <Poco/Base64Encoder.h>
#include <Poco/Base64Decoder.h>
#include <iostream>
#include <sstream>

#ifdef _MSC_VER
#include <WinSock2.h>
#endif

CRteRedis::CRteRedis() : m_publish_context(nullptr)
, m_subscribe_context(nullptr)
, m_bRun(true)
, m_bRunHeartbeat(true)
, m_bSubscribe(false)
, m_nPort(0)
, m_messageCallback(nullptr)
, m_pContex(nullptr)
{
    //启动心跳线程
    m_bRunHeartbeat = true;
    m_HeartbeatThread = std::thread(&CRteRedis::HeartbeatThread, this);
}

CRteRedis::~CRteRedis()
{
    disconnect();
    Poco::Logger::get("RteLogger").debug("~CRteRedis()");
    m_bRunHeartbeat = false;
    m_HeartbeatThread.join();
}

void CRteRedis::setMessageCallback(SubdescribeCallback callback, void* pContext)
{
    std::lock_guard<std::mutex> lock(m_mutexCallback);
    m_messageCallback = callback;
    m_pContex = pContext;
}

/*******************************************************************************
* 函数名称：
* 功能描述：主要处理订阅消息接收,独立线程中处理
* 输入参数：
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/
void CRteRedis::run()
{
    redisReply* reply = nullptr;
    while (m_bRun)
    {
        if (REDIS_OK == redisGetReply(m_subscribe_context, (void**)&reply))
        {
            //reply里面是返回的数据有三个，0. message , 1.通道号，2.消息
            if (reply != nullptr && reply->elements == 3 && reply->element[2] != nullptr && reply->element[2]->str != nullptr)
            {
                //回调给业务层上报消息
                std::lock_guard<std::mutex> lock(m_mutexCallback);
                Poco::Logger::get("RteLogger").debug("ch: %s  msg:%s", std::string(reply->element[1]->str), std::string(reply->element[2]->str));
                if (m_messageCallback)
                {
                    m_messageCallback(reply->element[1]->str, reply->element[2]->str, m_pContex);
                }
                std::cout << std::string(reply->element[1]->str) << "  " << std::string(reply->element[2]->str) << std::endl;
            }
            else if(reply != nullptr && reply->str != nullptr)
            {
                Poco::Logger::get("RteLogger").debug("ch: %s  msg:%s", std::string(reply->str));
            }

            freeReplyObject(reply);
        }else {
                // 处理连接断开或其他错误
                Poco::Logger::get("RteLogger").error("Connection lost or error occurred. Reconnecting...");
                redisFree(m_subscribe_context);
                m_subscribe_context = nullptr;

                // 重新连接并订阅
                if (create_subscribe_context()) {
                    // 处理重新连接错误
                    Poco::Logger::get("RteLogger").error("Failed to reconnect to Redis: %s", std::string(m_subscribe_context->errstr));
                    Poco::Thread::sleep(1000);
                    continue;
                }
                redisReply* reply = (redisReply*)redisCommand(m_subscribe_context, m_strCmdSubscribe.c_str());
                if (reply == nullptr)
                {
                    Poco::Logger::get("RteLogger").error("subscribe command failed!");
                    Poco::Thread::sleep(1000);
                    continue;
                }

                // 释放资源
                freeReplyObject(reply);
                m_bSubscribe = true;
        }
        Poco::Thread::sleep(1);
    }
    Poco::Logger::get("RteLogger").debug("redis subscribe thread exit");
}

/*******************************************************************************
* 函数名称：
* 功能描述：连接redis服务器
* 输入参数：strHost 服务器地址
*			nPort 服务器端口
* 输出参数：
* 返 回 值：
* 其它说明：
* 修改日期		修改人			修改内容
* ------------------------------------------------------------------------------
* @@Today		张斌	      	创建
*******************************************************************************/
int CRteRedis::connect(std::string strHost, unsigned short nPort,std::string strAUTH)
{
    m_strIp = strHost;
    m_nPort = nPort;
    m_strAuth = strAUTH;

    try
    {
        if (create_subscribe_context())
            return -1;

        if (create_publish_context())
            return -1;
    }
    catch (const Poco::Exception& e)
    {
        Poco::Logger::get("RteLogger").warning("redis connect exception %s", std::string(e.what()));
        return -1;
    }

    //启动线程
    m_recvThread.start(*this);
    return 0;
}

int CRteRedis::disconnect()
{
    m_bRun = false;
    m_recvThread.join();
    {
        std::lock_guard<std::mutex> lock(m_mutexPublish);
        if (m_publish_context) {
            redisFree(m_publish_context);
            m_publish_context = nullptr;
        }
    }

    unsubscribe();
    Poco::Logger::get("RteLogger").information("redis disconnect.");
    return 0;
}

int CRteRedis::create_publish_context()
{
    std::lock_guard<std::mutex> lock(m_mutexPublish);
    struct timeval tv = { 0 };
    tv.tv_sec = 5;
    //创建发布上下文
    m_publish_context = redisConnectWithTimeout(m_strIp.c_str(), m_nPort, tv);

    // 检查连接是否成功
    if (m_publish_context == NULL || m_publish_context->err)
    {
        Poco::Logger::get("RteLogger").error("无法连接到 Redis 服务器：[%s][%d]%s", m_strIp, (int)m_nPort, std::string(m_publish_context->errstr));
        return -1;
    }

    if (m_strAuth.empty())
        return 0;

    if (!m_strAuth.compare("password"))
        return 0;

    // 执行 AUTH 命令，提供密码
    char buf[256] = { 0 };
    sprintf(buf, "AUTH %s", m_strAuth.c_str());
    redisReply* reply = (redisReply*)redisCommand(m_subscribe_context, buf);
    reply = (redisReply*)redisCommand(m_publish_context, buf);

    // 检查认证是否成功
    if (reply == NULL || reply->type == REDIS_REPLY_ERROR)
    {
        Poco::Logger::get("RteLogger").error("Redis AUTH err：%s", std::string(reply->str));
        freeReplyObject(reply);
        redisFree(m_publish_context);
        m_publish_context = nullptr;
        return -1;
    }
    freeReplyObject(reply);
    reply = NULL;

    Poco::Logger::get("RteLogger").information("Redis 认证成功!");
    return 0;
}

int CRteRedis::create_subscribe_context()
{
    struct timeval tv = { 0 };
    tv.tv_sec = 2;

    //创建订阅上下文
    m_subscribe_context = redisConnectWithTimeout(m_strIp.c_str(), m_nPort, tv);

    // 检查连接是否成功
    if (m_subscribe_context == NULL)
    {
        Poco::Logger::get("RteLogger").error("无法连接到 Redis 服务器：[%s][%d]", m_strIp, (int)m_nPort);
        return -1;
    }
    if (m_subscribe_context->err)
    {
        Poco::Logger::get("RteLogger").error("无法连接到 Redis 服务器：[%s][%d]%s", m_strIp, (int)m_nPort,std::string(m_subscribe_context->errstr));
        return -1;
    }

    if (m_strAuth.empty())
        return 0;

    if (!m_strAuth.compare("password"))
        return 0;

    // 执行 AUTH 命令，提供密码
    char buf[256] = { 0 };
    sprintf(buf, "AUTH %s", m_strAuth.c_str());
    redisReply* reply = (redisReply*)redisCommand(m_subscribe_context, buf);

    // 检查认证是否成功
    if (reply == NULL || reply->type == REDIS_REPLY_ERROR)
    {
        Poco::Logger::get("RteLogger").error("Redis AUTH err：%s", std::string(reply->str));
        freeReplyObject(reply);
        redisFree(m_subscribe_context);
        m_subscribe_context = nullptr;
        return -1;
    }
    freeReplyObject(reply);
    reply = NULL;
    return 0;
}

int CRteRedis::reconnect()
{
    disconnect();
    Poco::Thread::sleep(10);
    connect(m_strIp, m_nPort, m_strAuth);
    return 0;
}
bool CRteRedis::publish(std::string channel, std::string message, bool bEncode)
{
    if (!m_publish_context) {
        //初始化时连接失败，在这里在重连一次
        reconnect();
        return false;
    }
    {
        std::lock_guard<std::mutex> lock(m_mutexPublish);
        if (m_publish_context->err) {
            int nCount = 0;
            do
            {
                if (REDIS_OK == redisReconnect(m_publish_context))
                {
                    Poco::Logger::get("RteLogger").debug("publish reconnect ok");
                    break;
                }
                else {
                    Poco::Logger::get("RteLogger").error("publish reconnect failed");
                    //Poco::Thread::sleep(1000);
                    //nCount++;
                    //if (nCount > 3)
                    return false;
                }
            } while (/*nCount<3*/0);
        }
    }

    std::string strSend;


    if (bEncode) {
        std::ostringstream encodedStream;
        Poco::Base64Encoder encoder(encodedStream);
        encoder << message;
        encoder.close();

        strSend = encodedStream.str();
        Poco::Logger::get("RteLogger").debug("redis sendsrc:%s\nredis base64 %s\n", message, strSend);
    }
    else {
        strSend = message;
    }

    redisReply* reply = nullptr;
    {
        std::lock_guard<std::mutex> lock(m_mutexPublish);
        if (m_publish_context)
            reply = (redisReply*)redisCommand(m_publish_context, "PUBLISH %s %s", channel.c_str(), strSend.c_str());
    }

    if (reply == nullptr)
    {
        Poco::Logger::get("RteLogger").error("publish command failed!");
        //连接可能断开重新连接
        reconnect();
        return false;
    }
    else {
        Poco::Logger::get("RteLogger").information("publish command sucess");
    }

    //释放资源
    freeReplyObject(reply);
    return true;
}

bool CRteRedis::subscribe(std::vector<std::string>  vecChannel)
{
    if (vecChannel.size() == 0)
        return false;

    if (!m_subscribe_context || m_bSubscribe)
        return false;

    std::string strCmd;
    for (const auto& channel : vecChannel)
    {
        strCmd += " "+ channel;
    }

    char buf[256] = { 0 };
    sprintf(buf, "SUBSCRIBE%s", strCmd.c_str());
    redisReply* reply = (redisReply*)redisCommand(m_subscribe_context, buf);
    m_strCmdSubscribe = buf;
    if (reply == nullptr)
    {
        Poco::Logger::get("RteLogger").error("subscribe command failed!");
        return false;
    }

    // 释放资源
    freeReplyObject(reply);
    m_bSubscribe = true;

    //启动线程
    //m_recvThread.start(*this);
    return true;
}

bool CRteRedis::unsubscribe()
{
    if (!m_subscribe_context)
        return false;

    //redisCommand 会先把命令缓存到context中，然后调用RedisAppendCommand发送给redis
    //redis执行subscribe是阻塞，不会响应，不会给我们一个reply
    if (!m_strCmdSubscribe.empty()) {
        if (REDIS_ERR == redisAppendCommand(m_subscribe_context, "UNSUBSCRIBE%s", m_strCmdSubscribe.c_str()))
        {
            Poco::Logger::get("RteLogger").error("unsubscribe command failed");
            return false;
        }

        int done = 0;
        while (!done)
        {
            if (REDIS_ERR == redisBufferWrite(m_subscribe_context, &done))
            {
                Poco::Logger::get("RteLogger").error("-unsubscribe command failed");
                return false;
            }
        }
    }

    //m_bRun = false;
    //m_recvThread.join();

    //关闭订阅上下文并终止线程
    if (m_subscribe_context) {
        redisFree(m_subscribe_context);
        m_subscribe_context = nullptr;
    }
    m_strCmdSubscribe.clear();
    Poco::Logger::get("RteLogger").information("unsubscribe() ok");
    return true;
}

void CRteRedis::HeartbeatThread()
{
    std::condition_variable _cond;
    std::mutex _mutex;
    while (true)
    {
        // 25秒 < Redis默认300秒超时
        {
            std::unique_lock<std::mutex> lk(_mutex);
            _cond.wait_for(lk, std::chrono::seconds(25), [this] { return !m_bRunHeartbeat; });
        }
        redisReply* reply = nullptr;
        {
            // 加锁保证线程安全
            std::lock_guard<std::mutex> lock(m_mutexPublish);
            if (m_publish_context) {
                reply = (redisReply*)redisCommand(m_publish_context, "PING");
            }
        }

        if (reply == nullptr)
        {
            Poco::Logger::get("RteLogger").error("publish PING command failed!");
            //连接可能断开重新连接
            reconnect();
        }
        else {
            //释放资源
            Poco::Logger::get("RteLogger").debug("send heartbeat sucess.");
            freeReplyObject(reply);
        }
    }
}
