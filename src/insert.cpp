#include "insert.h"
#include "../external/bufforing-stm/src/mvcc.h"
#include "../external/bufforing-stm/src/oidGenerator.h"

tuple insertRowToTable(std::vector<allVars> data,std::vector<bool>bitmap,int64_t xactionId){
    tuple tupleObj;
    tupleObj.setData(xactionId, -1, INSERT, -1, -1, true, xactionId, bitmap, data);
    // Dodaj tuple do tabeli
    //table.addDataToBlock(tupleObj, -1, -1, -1,-1, -1, -1);
    return tupleObj;
}   