#pragma once
#include <vector>
#include <Poco/Thread.h>
#include <Poco/Runnable.h>
#include <Poco/Event.h>

/*rte c++接口启动时调用*/
class CRteForInterface : public Poco::Runnable
{
public:
	CRteForInterface();
	~CRteForInterface();

	void run();
	int Init(void* hWnd, std::vector<std::string>& args);
	int deInit();
	int InitLog();

private:
	Poco::Thread _thread;
	bool		 _bExit = false;
	Poco::Event       m_event;
};

