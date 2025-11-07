#pragma once
#include <Poco/Util/ServerApplication.h>
#include "Poco/Util/Option.h"
#include "Poco/Util/OptionSet.h"
#include "CMyHotHey.h"

class CRteApp : public Poco::Util::ServerApplication
{
public:
	CRteApp();
	~CRteApp();
	void initialize(Application& self);
	void setIcon();
public:
	int InitLog();
	int main(const std::vector<std::string>& args);
	CMyHotHey						m_hotHey;
};

