#include "insert.h"
#include "../external/bufforing-stm/src/mvcc.h"
#include "../external/bufforing-stm/src/oidGenerator.h"

void insertRowToTableWithMvcc(allTable &table, int64_t xmin, int64_t xmax, int32_t cid, int32_t infomask, int16_t hoff, bool bitmap, int64_t oid, std::vector<bool> bitMap, std::vector<allVars> data,int32_t nextblock, int32_t blockIndetification, int32_t pd_lsn, int16_t pd_checksum, int16_t pd_flags, int8_t contain_toast){
    tuple tupleObj;
    
    tupleObj.setData(xmin, xmax, cid, infomask, hoff, bitmap, oid, bitMap, data);
    
    // Dodaj tuple do tabeli
    table.addDataToBlock(tupleObj, nextblock, blockIndetification, pd_lsn, pd_checksum, pd_flags, contain_toast);
}