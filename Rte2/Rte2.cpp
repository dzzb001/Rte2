// Rte2.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include <iostream>
#include "CRteApp.h"

#include <SceneCore/interface/Interface.h>
#include <osgViewer/Viewer>

#pragma execution_character_set("utf-8")

#ifndef  ENABLE_RTE2_INTERFACE

#include <iostream>

int main(int argc, char* argv[])
{
    CRteApp app;
    app.run(argc, argv);
    return 0;
}
#endif // ! ENABLE_RTE2_INTERFACE
