#pragma once

#include <map>
#include <string>
#include <vector>


struct Config {
    int                                version             = 1;
    std::vector<std::string>           entityTypeNamesToClean; // 要清除的离线生物类型名列表
};
