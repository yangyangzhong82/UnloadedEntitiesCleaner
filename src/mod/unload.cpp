#include "ll/api/service/Bedrock.h"
#include "mc/world/level/Level.h"
#include "mc\world\level\storage\DBStorage.h"

#include "logger.h"
#include "mc/nbt/CompoundTag.h"
#include "mc/world/level/storage/LevelStorageWriteBatch.h"
#include "mc\world\level\storage\LevelStorage.h"
#include "mc\world\level\storage\db_helpers\Category.h"
#include "Config/ConfigManager.h" 
#include <algorithm>
#include <cstdint> 
#include <iomanip> 
#include <sstream> 



namespace my_mod {


// 辅助函数：将std::string_view转换为十六进制字符串
std::string to_hex_string(std::string_view sv) {
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (unsigned char c : sv) {
        ss << std::setw(2) << static_cast<int>(c);
    }
    return ss.str();
}

void ta() {
    auto        level = ll::service::getLevel();
    auto&       db    = level->getLevelStorage();
    auto&       dbs   = static_cast<DBStorage&>(db);
    std::string searchPrefix;
    searchPrefix.reserve(19);      // 预分配19字节以提高效率
    searchPrefix += "actorprefix"; // 11字节的前缀
    // 将8字节的int64_t storageKey以二进制形式追加到字符串后面
    int deletedCount = 0;
    int skippedCount = 0; // 跳过计数器

    const auto& entityTypeNamesToClean = ConfigManager::getInstance().get().entityTypeNamesToClean;
    bool        filterEnabled          = !entityTypeNamesToClean.empty();

    logger.info("开始清除离线生物数据...");
    if (filterEnabled) {
        logger.info("已启用生物类型筛选。将清除以下类型：");
        for (const auto& typeName : entityTypeNamesToClean) {
            logger.info("- {}", typeName);
        }
    } else {
        logger.info("未启用生物类型筛选。将清除所有离线生物。");
    }

    dbs.forEachKeyWithPrefix(
        "actorprefix",
        DBHelpers::Category::Actor,
        [&dbs, &deletedCount, &skippedCount, &entityTypeNamesToClean, filterEnabled](::std::string_view key, ::std::string_view value) {
            std::string fullKey = "actorprefix";
            fullKey.append(key.data(), key.length()); // 完整的键是 "actorprefix" + storageKey

            // logger.info("Found actor key (hex): {}", to_hex_string(fullKey)); 

            if (key.length() == 8) {
                // int64_t storageKey_decimal = *reinterpret_cast<const int64_t*>(key.data()); 
                // logger.info("Extracted storageKey (decimal): {}", storageKey_decimal); 
                auto nbt = dbs.getCompoundTag(fullKey, DBHelpers::Category::Actor);
                if (nbt && nbt->contains("identifier", Tag::Type::String)) {
                    std::string identifier = (std::string)(*nbt)["identifier"];
                    // logger.info("Extracted identifier: {}", identifier); 

                    bool shouldDelete = false;
                    if (!filterEnabled) {
                        shouldDelete = true; // 如果没有筛选，则删除所有
                    } else {
                        // 检查identifier是否在配置列表中
                        if (std::find(entityTypeNamesToClean.begin(), entityTypeNamesToClean.end(), identifier) != entityTypeNamesToClean.end()) {
                            shouldDelete = true;
                        }
                    }

                    if (shouldDelete) {
                        dbs.deleteData(fullKey, DBHelpers::Category::Actor);
                        //logger.info("已删除离线生物数据 (类型: {}, 键: {})", identifier, to_hex_string(fullKey));
                        deletedCount++;
                    } else {
                        //logger.info("跳过离线生物 (类型: {}, 键: {})", identifier, to_hex_string(fullKey));
                        skippedCount++;
                    }

                } else {
                    logger.warn(
                        "NBT不包含'identifier'字符串，键 (hex): {}",
                        to_hex_string(fullKey)
                    );
                    // 对于没有identifier的NBT，如果未启用筛选，也进行删除
                    if (!filterEnabled) {
                        dbs.deleteData(fullKey, DBHelpers::Category::Actor);
                        //logger.info("已删除无identifier的离线生物数据 (键: {})", to_hex_string(fullKey));
                        deletedCount++;
                    } else {
                        //logger.info("跳过无identifier的离线生物 (键: {})", to_hex_string(fullKey));
                        skippedCount++;
                    }
                }
            } else {
                logger
                    .warn("键长度不是8字节 (实际长度: {}): {}", key.length(), to_hex_string(key));
                // 对于键长度不为8的，如果未启用筛选，也进行删除
                if (!filterEnabled) {
                    dbs.deleteData(fullKey, DBHelpers::Category::Actor);
                    logger.info("已删除键长度异常的离线生物数据 (键: {})", to_hex_string(fullKey));
                    deletedCount++;
                } else {
                    logger.info("跳过键长度异常的离线生物 (键: {})", to_hex_string(fullKey));
                    skippedCount++;
                }
            }
        }
    );
    logger.info("离线生物数据清除完成。总计删除: {}，总计跳过: {}", deletedCount, skippedCount);
}
}
