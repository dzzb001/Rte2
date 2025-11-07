#ifndef _RTE2_INTERFACE_
#include <vector>
#include <string>

#ifdef _MSC_VER
#include <Windows.h>
#define RTE2_API __declspec(dllexport)
#elif defined(__GNUC__) ||defined(__APPLE__)
#define RTE2_API 
#else
// 其他不支持的编译器需要自己实现这个方法
#error unexpected c complier (msc/gcc), Need to implement this method for demangle
#endif

class RTE2_API CRte2Interface
{
public:
	CRte2Interface();
	~CRte2Interface();

	int Init(void *hWnd, std::vector<std::string> args);
	int DeInit();
};

#endif // !_RTE2_INTERFACE_


