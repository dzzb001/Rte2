#ifndef _C_DONGLE_AUTH_H_
#define _C_DONGLE_AUTH_H_
#include <string>
#include <vector>
#include <stdint.h>
#ifdef _MSC_VER
#include <Windows.h>
#define DLLIMPORT __declspec(dllimport)
#elif defined(__GNUC__) ||defined(__APPLE__)
#define DLLIMPORT
#else
// 其他不支持的编译器需要自己实现这个方法
#error unexpected c complier (msc/gcc), Need to implement this method for demangle
#endif


  struct RtePoi
{ 
	std::string id;
	std::vector< std::string> tags;
	 
};


  struct RteEffect
{
	std::string id;
	std::vector< std::string> tags;
};

  struct RtePathBrower
{
	std::string id;
	std::vector< std::string> tags;
};

  struct RtevirualCamera
{
	std::string id;
	std::vector< std::string> tags;
	bool	isVideoTrack = false;
};
  struct RtevideoPannel
{
	std::string id;
	std::vector< std::string> tags;
	uint32_t videoChannel = 0;
	bool	isVideoFusion  = false;
};

 

struct RteInfo
{
	std::string appid;
	std::string projectid;
	std::vector<RtePoi> pois;
	std::vector < RteEffect> effects;
	std::vector < RtePathBrower> pathBrowers;
	std::vector < RtevirualCamera> virualcameras;
	std::vector < RtevideoPannel> videopannels;
};

typedef void(*set_rte_info_result_callback)(uint32_t, const char *);
typedef uint32_t(*set_rte_info_callback)(struct RteInfo& rte_info);


class DLLIMPORT cdongle_auth_mgr
{
public:
	cdongle_auth_mgr();
	~cdongle_auth_mgr();


public:
	// 连接服务ip和port 
	void connect(const char* ip, uint16_t port);
	// 停止服务
	void stop();
public:
	//注册上报Rte的信息  注册函数调用没有问题返回0 有问题返回大于0就可以了
	//void send_rte_info(const RteInfo& rte_info);
	// 

	void set_register_rte_info_callback(set_rte_info_callback callback);
	
	// 注册返回消息
	void set_register_result(set_rte_info_result_callback callback);
public:
	bool m_init;
};

#endif // _C_DONGLE_AUTH_H_