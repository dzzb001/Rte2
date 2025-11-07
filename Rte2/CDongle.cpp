#include "CDongle.h"
#include "Poco/Logger.h"
#include "Config.h"
#include "cJSON.h"

namespace RTE_AUTH {
	CDongle CDongle::s_Dongle;

	CDongle::CDongle() : m_ResourceManager(NULL),
		m_nState(-1)
	{
	}

	CDongle::~CDongle()
	{
	}

	uint32_t CDongle::set_rte_info_callback_s(struct RteInfo& rte_info)
	{
		if (s_Dongle.m_ResourceManager) {

			rte_info.appid = Config::CConfig::GetInstance().GetAppId();
			rte_info.projectid = s_Dongle.m_ResourceManager->GetProjectId();

			if(!rte_info.projectid.compare(""))
				Poco::Logger::get("RteLogger").warning("appid %s : projectid is %s", rte_info.appid, rte_info.projectid);
			//填充RteInfo
			//获取poi  			"type": [4, 25, 26, 28, 49] ,
			std::string jsonRequest = R"(
				{   
					"type": [4, 49],
					"@FCondition": ["type"],
					"@Column": [{ "guid": "guid"},{ "tagList": "tagList"},{"elementData":["_chaseData","_subVecData","_videoType"]}]
				}
			)";
			std::string strRespone;
			s_Dongle.m_ResourceManager->getElement(jsonRequest, strRespone);

			do
			{
				cJSON* data = cJSON_Parse(strRespone.c_str());
				if (data) {
					if (cJSON_IsArray(data)) {
						int nCout = cJSON_GetArraySize(data);
						for (size_t i = 0; i < nCout; i++)
						{
							cJSON* pItem = cJSON_GetArrayItem(data, i);
							cJSON* pItemSub = pItem->child;

							if (!pItemSub && !cJSON_IsArray(pItemSub))
								continue;

							std::string strName = pItemSub->string;
							if (!strcmp("VideoPannel", pItemSub->string))
							{
								int nCount2 = cJSON_GetArraySize(pItemSub);
								for (size_t i = 0; i < nCount2; i++)
								{
									RtevideoPannel  pannel;
									cJSON* pItemSub2 = cJSON_GetArrayItem(pItemSub, i);

									cJSON* guid = cJSON_GetObjectItem(pItemSub2, "guid");
									cJSON* tagList = cJSON_GetObjectItem(pItemSub2, "tagList");
									cJSON* elementData = cJSON_GetObjectItem(pItemSub2, "elementData");

									if (!guid || !tagList || !elementData)
										continue;
									
									if (guid->valuestring)
										pannel.id = guid->valuestring;

									//解析taglist
									if (cJSON_IsArray(tagList)) {
										int nSizeTag = cJSON_GetArraySize(tagList);
										for (size_t i = 0; i < nSizeTag; i++)
										{
											cJSON* item = cJSON_GetArrayItem(tagList, i);
											if (item && item->child && item->child->string) {
												pannel.tags.push_back(item->child->string);
											}
										}
									}

									//解析 elementData
									cJSON* _subVecData = cJSON_GetObjectItem(elementData, "_subVecData");
									if (_subVecData && cJSON_IsArray(_subVecData))
									{
										pannel.videoChannel = cJSON_GetArraySize(_subVecData);
									}

									cJSON* _videoType = cJSON_GetObjectItem(elementData, "_videoType");

									if (!_videoType)
										continue;
									pannel.isVideoFusion = _videoType->valueint;

									rte_info.videopannels.push_back(pannel);
								}
							}
							else if (!strcmp("Effect", pItemSub->string)) {
								int nCount2 = cJSON_GetArraySize(pItemSub);
								for (size_t i = 0; i < nCount2; i++)
								{
									RteEffect  effect;
									cJSON* pItemSub2 = cJSON_GetArrayItem(pItemSub, i);

									cJSON* guid = cJSON_GetObjectItem(pItemSub2, "guid");
									cJSON* tagList = cJSON_GetObjectItem(pItemSub2, "tagList");
									cJSON* elementData = cJSON_GetObjectItem(pItemSub2, "elementData");

									if (!guid || !tagList || !elementData)
										continue;

									if (guid->valuestring)
										effect.id = guid->valuestring;

									//解析taglist
									if (cJSON_IsArray(tagList)) {
										int nSizeTag = cJSON_GetArraySize(tagList);
										for (size_t i = 0; i < nSizeTag; i++)
										{
											cJSON* item = cJSON_GetArrayItem(tagList, i);
											if (item && item->child && item->child->string) {
												effect.tags.push_back(item->child->string);
											}
										}
									}

									rte_info.effects.push_back(effect);
								}
							}
							else if (!strcmp("Poi", pItemSub->string)) {
								int nCount2 = cJSON_GetArraySize(pItemSub);
								for (size_t i = 0; i < nCount2; i++)
								{
									RtePoi  poi;
									cJSON* pItemSub2 = cJSON_GetArrayItem(pItemSub, i);

									cJSON* guid = cJSON_GetObjectItem(pItemSub2, "guid");
									cJSON* tagList = cJSON_GetObjectItem(pItemSub2, "tagList");
									cJSON* elementData = cJSON_GetObjectItem(pItemSub2, "elementData");

									if (!guid || !tagList || !elementData)
										continue;

									if (guid->valuestring)
										poi.id = guid->valuestring;

									//解析taglist
									if (cJSON_IsArray(tagList)) {
										int nSizeTag = cJSON_GetArraySize(tagList);
										for (size_t i = 0; i < nSizeTag; i++)
										{
											cJSON* item = cJSON_GetArrayItem(tagList, i);
											if (item && item->child && item->child->string) {
												poi.tags.push_back(item->child->valuestring);
											}
										}
									}

									rte_info.pois.push_back(poi);
								}
							}
							else if (!strcmp("PathBrowser", pItemSub->string)) {
								int nCount2 = cJSON_GetArraySize(pItemSub);
								for (size_t i = 0; i < nCount2; i++)
								{
									RtePathBrower  path;
									cJSON* pItemSub2 = cJSON_GetArrayItem(pItemSub, i);

									cJSON* guid = cJSON_GetObjectItem(pItemSub2, "guid");
									cJSON* tagList = cJSON_GetObjectItem(pItemSub2, "tagList");
									cJSON* elementData = cJSON_GetObjectItem(pItemSub2, "elementData");

									if (!guid || !tagList || !elementData)
										continue;

									if (guid->valuestring)
										path.id = guid->valuestring;

									//解析taglist
									if (cJSON_IsArray(tagList)) {
										int nSizeTag = cJSON_GetArraySize(tagList);
										for (size_t i = 0; i < nSizeTag; i++)
										{
											cJSON* item = cJSON_GetArrayItem(tagList, i);
											if (item && item->child && item->child->string) {
												path.tags.push_back(item->child->valuestring);
											}
										}
									}

									rte_info.pathBrowers.push_back(path);
								}
							}
							else if (!strcmp("VirtualCamera", pItemSub->string)) {
								int nCount2 = cJSON_GetArraySize(pItemSub);
								for (size_t i = 0; i < nCount2; i++)
								{
									RtevirualCamera  camera;
									cJSON* pItemSub2 = cJSON_GetArrayItem(pItemSub, i);

									cJSON* guid = cJSON_GetObjectItem(pItemSub2, "guid");
									cJSON* tagList = cJSON_GetObjectItem(pItemSub2, "tagList");
									cJSON* elementData = cJSON_GetObjectItem(pItemSub2, "elementData");

									if (!guid || !tagList || !elementData)
										continue;

									if (guid->valuestring)
										camera.id = guid->valuestring;

									//解析taglist
									if (cJSON_IsArray(tagList)) {
										int nSizeTag = cJSON_GetArraySize(tagList);
										for (size_t i = 0; i < nSizeTag; i++)
										{
											cJSON* item = cJSON_GetArrayItem(tagList, i);
											if (item && item->child && item->child->string) {
												camera.tags.push_back(item->child->valuestring);
											}
										}
									}

									//解析 elementData
									cJSON* _chaseData = cJSON_GetObjectItem(elementData, "_chaseData");
									if (_chaseData)
									{
										cJSON* _isEnable = cJSON_GetObjectItem(_chaseData, "_isEnable");
										if(_isEnable)
											camera.isVideoTrack = _isEnable->type == cJSON_True ? true : false;
									}
									rte_info.virualcameras.push_back(camera);
								}
							}
						}
					}
				}
			} while (0);
			Poco::Logger::get("RteLogger").debug("appid %s : projectid %s", rte_info.appid, rte_info.projectid);
		}
		return 0;
	}

	void CDongle::set_rte_info_result_callback_s(uint32_t nRet, const char* des)
	{
		s_Dongle.m_nState = nRet;
		Interface::setLicenseState(nRet);
	}

	void CDongle::Init(const char* ip, unsigned int nPort)
	{
		m_auth.set_register_rte_info_callback(set_rte_info_callback_s);
		m_auth.set_register_result(set_rte_info_result_callback_s);

		m_auth.connect(ip, nPort);
	}

	void CDongle::deInit()
	{
		m_auth.stop();
	}
}