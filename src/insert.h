#ifndef INSERT_H
#define INSERT_H
#include <iostream>
#include <vector>
#include <cstdint>
#include "../external/memory-mgmt/src/alltable.h"
#include "../external/memory-mgmt/src/typeManagerAllVarsTypes.h"
#include "../external/bufforing-stm/src/cid.h"


tuple insertRowToTable(std::vector<allVars> data, std::vector<bool> bitmap,int64_t xactionId);

#endif

