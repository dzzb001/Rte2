#pragma once

#include <Poco/Thread.h>
#include <Poco/Runnable.h>

#include <iostream>

class CMyHotHey : public Poco::Runnable
{
public:
	CMyHotHey() {};
	~CMyHotHey() {};

	bool Start();
	bool End();

	bool HandleHotkey(int hotkeyId);
	void run();

	Poco::Thread threadMessage;
public:
	bool		m_bShowFPM = true;//是否显示第一人称
};

