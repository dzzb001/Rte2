#ifndef _RTE2_INTERFACE_
#include "CRte2Interface.h"
#include "CRteForInterface.h"
#include "CRteApp.h"

CRteForInterface* g_Interface = nullptr;

RTE2_API CRte2Interface::CRte2Interface()
{

}

RTE2_API CRte2Interface::~CRte2Interface()
{

}

RTE2_API int CRte2Interface::Init(void* hWnd, std::vector<std::string> args)
{
	if (!g_Interface) {
		g_Interface = new CRteForInterface();
		return g_Interface->Init(hWnd, args);
	}
	else
		return -1;
}

RTE2_API int CRte2Interface::DeInit()
{
	if (g_Interface) {
		g_Interface->deInit();
		delete g_Interface;
		g_Interface = nullptr;
		return 0;
	}
	else
		return -1;
}
#endif // !_RTE2_INTERFACE_