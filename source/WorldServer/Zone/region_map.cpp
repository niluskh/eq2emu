

#include "region_map.h"
#include "region_map_v1.h"
#include "../../common/Log.h"


#ifdef WIN32
#define _snprintf snprintf
#include <WinSock2.h>
#include <windows.h>
#endif

#include <boost/regex.hpp>
#include <boost/filesystem.hpp>
#include <boost/foreach.hpp> 
#include <boost/algorithm/string.hpp>
#include <algorithm>
#include <cctype>
#include <stdio.h>
#include <fstream>
#include <string.h>

/**
 * @param name
 * @return
 */
inline bool file_exists(const std::string& name) {
	std::ifstream f(name.c_str());
	return f.good();
}

/**
 * @param zone_name
 * @return
 */
RegionMap* RegionMap::LoadRegionMapfile(std::string filename, std::string zone_name) {
	std::string loadedFile = "Regions/";
	loadedFile += filename;
	loadedFile += ".EQ2Region";
	FILE* f = fopen(loadedFile.c_str(), "rb");

	LogWrite(REGION__DEBUG, 7, "Region", "Attempting load of %s", filename.c_str());

	if (!f)
	{
		LogWrite(REGION__ERROR, 7, "Region", "Failed to load of %s", filename.c_str());
		return nullptr;
	}

	// Read the string for the zone file name this was created for
	int8 strSize;
	char name[256];
	if (fread(&strSize, sizeof(int8), 1, f) != 1) {
		fclose(f);
		return nullptr;
	}
	LogWrite(REGION__DEBUG, 7, "Region", "strSize = %u", strSize);

	size_t len = fread(&name, sizeof(char), strSize, f);
	name[len] = '\0';
	LogWrite(REGION__DEBUG, 7, "Region", "name = %s", name);

	string inFileName(name);
	boost::algorithm::to_lower(inFileName);
	string zoneNameLwr(zone_name);
	boost::algorithm::to_lower(zoneNameLwr);

	std::size_t found = inFileName.find(zoneNameLwr);
	// Make sure file contents are for the correct zone
	if (found == std::string::npos) {
		fclose(f);
		LogWrite(REGION__ERROR, 0, "Region", "RegionMap::LoadRegionMapfile() map contents (%s) do not match its name (%s).", inFileName.c_str(), zoneNameLwr.c_str());
		return nullptr;
	}
	
	int32 regionMapVersion;
	if (fread(&regionMapVersion, sizeof(int32), 1, f) != 1) {
		fclose(f);
		return nullptr;
	}
	LogWrite(REGION__INFO, 0, "Region", "Loading %s RegionMapVersion = %u", name, regionMapVersion);

	RegionMapV1* regionmap = new RegionMapV1();
	regionmap->Load(f, zoneNameLwr, regionMapVersion);

	return regionmap;
}


void RegionMapRange::AddVersionRange(std::string zoneName) {
  boost::filesystem::path targetDir("Regions/");

  // crash fix since the dir isn't present
  if(!boost::filesystem::is_directory(targetDir))
  {
	LogWrite(REGION__ERROR, 7, "Region", "Unable to find directory %s", targetDir.c_str());
  	return;
  }

  boost::filesystem::recursive_directory_iterator iter(targetDir), eod;
  boost::smatch base_match;
  std::string formula = "(.*\\/|.*\\\\)((" + zoneName + ")(\\-([0-9]+)\\-([0-9]+))?)\\.EQ2Region$";
  boost::regex re(formula.c_str());
  LogWrite(REGION__INFO, 0, "Region", "Region Formula to match: %s\n", formula.c_str());

  BOOST_FOREACH(boost::filesystem::path
    const & i, make_pair(iter, eod)) {
    if (is_regular_file(i)) {
		std::string fileName(i.string());
      if (boost::regex_match(fileName, base_match, re)) {
		const std::string matchedName = base_match[2].str();
		const std::string minVersionText = base_match[5].str();
		const std::string maxVersionText = base_match[6].str();
        LogWrite(REGION__INFO, 0, "Region", "Region to Load: %s, size: %i, string: %s, min: %s, max: %s\n", fileName.c_str(), base_match.size(), matchedName.c_str(), minVersionText.c_str(), maxVersionText.c_str());
        RegionMap * regionmap = RegionMap::LoadRegionMapfile(matchedName.c_str(), zoneName);

        int32 min_version = 0, max_version = 0;
		if (!minVersionText.empty()) {
			min_version = atoul(minVersionText.c_str());
			max_version = atoul(maxVersionText.c_str());
		}
        version_map.insert(std::make_pair(new VersionRange(min_version, max_version), regionmap));
      }
    }
  }
}