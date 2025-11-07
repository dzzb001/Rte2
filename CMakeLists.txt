cmake_minimum_required(VERSION 3.5)

project(Rte2)

if(NOT DEFINED OSG_PATH)
    message(FATAL_ERROR "OSG_PATH is not defined. Please pass -DOSG_PATH=your_osg_path to cmake.")
endif()

# 通过命令行参数传递 CMAKE_BUILD_INCLUDE_DIR
if(NOT DEFINED CMAKE_BUILD_INCLUDE_DIR)
    message(FATAL_ERROR "CMAKE_BUILD_INCLUDE_DIR is not defined. Please pass -DCMAKE_BUILD_INCLUDE_DIR=your_include_dir to cmake.")
endif()

if(NOT DEFINED SYZ_SDK_VERSION)
    message(FATAL_ERROR "SYZ_SDK_VERSION is not defined. Please pass -DSYZ_SDK_VERSION= sdk branch name.")
endif()

if(NOT DEFINED POCO_PATH)
	message(FATAL_ERROR "POCO_PATH is not defined. Please pass -DSYZ_SDK_VERSION= sdk branch name.")
endif()

#set(CMAKE_CXX_FLAGS         "-std=c++17")
SET(CMAKE_OSG_DIR ${OSG_PATH})
SET(CMAKE_CURRENT_DIR ../)
SET(CMAKE_CURRENT_SOURCE_DIR ./Rte2)


# 添加可执行文件并指定特定目录下的源文件
file(GLOB SOURCES "Rte2/*.cpp" "Rte2/*.h")  # 匹配指定目录下的所有 .cpp 文件


# 设置特定构建类型的编译器选项和预处理器定义
if(WIN32)

	# 添加自定义的构建配置
	set(CMAKE_CONFIGURATION_TYPES "Debug;Release;DllRelease;")

	# 设置默认的构建类型
	if(NOT CMAKE_BUILD_TYPE)
		set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Choose the type of build." FORCE)
	endif()

	# 设置这些构建类型的链接器标志为空字符串

	set(CMAKE_EXE_LINKER_FLAGS_DEBUG "")
	set(CMAKE_EXE_LINKER_FLAGS_RELEASE "")
	set(CMAKE_EXE_LINKER_FLAGS_DLLRELEASE "")


	###################release with debug config
	 # 确保生成调试信息
	set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /Zi")
	set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} /DEBUG /OPT:REF /OPT:ICF")
	###################set end
	
	if(CMAKE_BUILD_TYPE STREQUAL "Debug")
		# 设置 Debug 构建类型的编译器选项和预处理器定义
		add_executable(Rte2 ${SOURCES} Rte2/Rte2.rc)
		# 如果需要包含头文件目录，可以使用类似下面的方式
        target_include_directories(Rte2 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/jiami ${POCO_PATH}/include ${CMAKE_BUILD_INCLUDE_DIR}/${SYZ_SDK_VERSION}/BuilderSDK/include ./hiredis/include 
        ${CMAKE_OSG_DIR}/osg/include
        ${CMAKE_OSG_DIR}/osgearth/include
		${CMAKE_OSG_DIR}/datacore/include
        )
		target_compile_definitions(Rte2 PRIVATE _CONSOLE ENABLE_OSG_HEADERS)
	elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
		# 设置 verseRelease 构建类型的编译器选项和预处理器定义
		add_executable(Rte2 ${SOURCES} ${GLOBSetting_SOURCES} Rte2/Rte2.rc)
		# 如果需要包含头文件目录，可以使用类似下面的方式
        target_include_directories(Rte2 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/jiami ${POCO_PATH}/include ${CMAKE_BUILD_INCLUDE_DIR}/${SYZ_SDK_VERSION}/BuilderSDK/include ./hiredis/include 
        ${CMAKE_OSG_DIR}/osg/include
        ${CMAKE_OSG_DIR}/osgearth/include
		${CMAKE_OSG_DIR}/datacore/include
        )
		target_compile_definitions(Rte2 PRIVATE _CONSOLE ENABLE_OSG_HEADERS BUILD_SDK_VERSE)
	elseif(CMAKE_BUILD_TYPE STREQUAL "DllRelease")
		# 设置 verseDllRelease 构建类型的编译器选项和预处理器定义
		add_library(Rte2 SHARED ${SOURCES} ${GLOBSetting_SOURCES})
		# 如果需要包含头文件目录，可以使用类似下面的方式
        target_include_directories(Rte2 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/jiami ${POCO_PATH}/include ${CMAKE_BUILD_INCLUDE_DIR}/${SYZ_SDK_VERSION}/BuilderSDK/include ./hiredis/include 
        ${CMAKE_OSG_DIR}/osg/include
        ${CMAKE_OSG_DIR}/osgearth/include
		${CMAKE_OSG_DIR}/datacore/include
        )
		target_compile_definitions(Rte2 PRIVATE _CONSOLE ENABLE_OSG_HEADERS BUILD_SDK_VERSE ENABLE_RTE2_INTERFACE)
	endif()
elseif (UNIX)  
  find_package(OpenMP)
  if (OPENMP_FOUND)
      message("OPENMP FOUND")
      set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${OpenMP_C_FLAGS} -Wl,--copy-dt-needed-entries")
      set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS} -Wl,--copy-dt-needed-entries")
  endif()
		add_executable(Rte2 ${SOURCES})
		# 如果需要包含头文件目录，可以使用类似下面的方式
        target_include_directories(Rte2 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} 
        ${CMAKE_CURRENT_SOURCE_DIR}/jiami
        ${POCO_PATH}/include
        ${CMAKE_BUILD_INCLUDE_DIR}/include
        /usr/include
        ${CMAKE_OSG_DIR}/osg/include
        ${CMAKE_OSG_DIR}/osgearth/include
		${CMAKE_OSG_DIR}/datacore/include
        )
		target_compile_definitions(Rte2 PRIVATE _CONSOLE ENABLE_OSG_HEADERS BUILD_SDK_VERSE)
endif()

# 检查操作系统类型，设置特定的编译选项
if (WIN32)
    # Windows 平台特定设置
    # 可以在这里添加 Windows 平台特定的编译选项、链接库等
	
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /GL")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} /GL")
	

	# 设置堆栈保留 16MB，提交 1MB
    target_link_options(Rte2 PRIVATE "/STACK:16777216")
    target_link_options(Rte2 PRIVATE "/HEAP:16777216")
	# 链接库文件到目标
	target_link_libraries(Rte2 PUBLIC 
		${POCO_PATH}/lib/PocoFoundation.lib
		${POCO_PATH}/lib/PocoNet.lib
		${POCO_PATH}/lib/PocoUtil.lib
		${CMAKE_CURRENT_DIR}hiredis/lib/hiredis
		${CMAKE_CURRENT_DIR}Rte2/jiami/x64/Release/dongle_client
		${CMAKE_OSG_DIR}/osg/lib/syz.lib
		${CMAKE_OSG_DIR}/osg/lib/syzViewer.lib
		${CMAKE_OSG_DIR}/osg/lib/syzWidget.lib
		${CMAKE_OSG_DIR}/osg/lib/syzGA.lib
		${CMAKE_OSG_DIR}/osg/lib/syzUtil.lib
		${CMAKE_OSG_DIR}/osg/lib/syzDB.lib
		${CMAKE_BUILD_INCLUDE_DIR}/${SYZ_SDK_VERSION}/BuilderSDK/lib/Release/sceneCore.lib
		${CMAKE_OSG_DIR}/datacore/lib/DataCore.lib
	)
elseif (UNIX)
    # Linux 平台特定设置
    # 可以在这里添加 Linux 平台特定的编译选项、链接库等
	  #set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -flto")
	  #set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -flto")
    message(${CMAKE_BINARY_DIR})
    target_link_options(Rte2 PRIVATE "-Wl,-rpath=./")
    target_link_libraries(Rte2 PUBLIC
    	${POCO_PATH}/lib/libPocoFoundation.so
    	${POCO_PATH}/lib/libPocoNet.so
    	${POCO_PATH}/lib/libPocoUtil.so
      -lhiredis
      /workspace/depend_plus/rte_plugins/libdongle_client.so
      ${CMAKE_BUILD_INCLUDE_DIR}/lib/libSceneCore.so
	  ${CMAKE_OSG_DIR}/osg/lib/libsyz.so
	  ${CMAKE_OSG_DIR}/osg/lib/libsyzViewer.so
	  ${CMAKE_OSG_DIR}/osg/lib/libsyzWidget.so
	  ${CMAKE_OSG_DIR}/osg/lib/libsyzGA.so
	  ${CMAKE_OSG_DIR}/osg/lib/libsyzUtil.so
	  ${CMAKE_OSG_DIR}/osg/lib/libsyzDB.so
      ${CMAKE_OSG_DIR}/osgverse/lib/libsyzVerseAnimation.a
      ${CMAKE_OSG_DIR}/osgverse/lib/libsyzVerseDependency.a
      ${CMAKE_OSG_DIR}/osgverse/lib/libsyzVerseModeling.a
      ${CMAKE_OSG_DIR}/osgverse/lib/libsyzVersePipeline.a
      ${CMAKE_OSG_DIR}/osgverse/lib/libsyzVerseScript.a
      ${CMAKE_OSG_DIR}/osgverse/lib/libsyzVerseUI.a
      /workspace/depend_plus/rte_plugins/libsyzdb_syzearth_engine_mp.so  
    pthread
	)
endif ()

set_property(TARGET Rte2 PROPERTY CXX_STANDARD 17)