#ifndef INSERT_H
#define INSERT_H
#include <iostream>
#include <vector>
#include <cstdint>
#include "../external/memory-mgmt/src/alltable.h"
#include "../external/memory-mgmt/src/typeManagerAllVarsTypes.h"
#include "../external/bufforing-stm/src/cid.h"

void insertRowToTableWithMvcc(allTable &table, int64_t xmin, int64_t xmax, int32_t cid, int32_t infomask, int16_t hoff, bool bitmap, int64_t oid, std::vector<bool> bitMap, std::vector<allVars> data,int32_t nextblock, int32_t blockIndetification, int32_t pd_lsn, int16_t pd_checksum, int16_t pd_flags, int8_t contain_toast);

void insertRowToTable(allTable &table, std::vector<allVars> data, std::vector<bool> bitmap);

#endif

