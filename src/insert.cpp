#include "insert.h"
#include "../external/bufforing-stm/src/mvcc.h"
#include "../external/bufforing-stm/src/oidGenerator.h"

void insertRowToTable(allTable &table,std::vector<allVars> data,std::vector<bool>bitmap){
    tuple tupleObj;
    
    
    tupleObj.setData(getTransactionAndIncrement(), -1, INSERT, -1, -1, true, getObjectIdAndIncrement(), bitmap, data);
    
    // Dodaj tuple do tabeli
    table.addDataToBlock(tupleObj, -1, -1, -1,-1, -1, -1);
}   