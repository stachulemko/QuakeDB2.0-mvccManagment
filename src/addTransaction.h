#ifndef ADDTRANSACTION_H
#define ADDTRANSACTION_H

#include <cstdint>
#include <iostream>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <pthread.h>
#include <atomic>
#include "../external/bufforing-stm/src/mvcc.h"
#include "../external/memory-mgmt/src/typeManagerAllVarsTypes.h"
#include <functional>
#include <iostream>
#include <chrono>
#include "../external/roleModel/src/roleThreadManager.h"
#include "../external/bufforing-stm/src/log.h"
#include <algorithm>
//database rules
enum isolationLevel {
    READ_COMMITTED = 1,
    REPEATABLE_READ = 2,
    SERIALIZABLE = 3
};


extern int32_t freeSpaceSize;
extern std::vector<int32_t> activeTransactions;
extern std::string tablesPath;
extern isolationLevel currentIsolationLevel;

//right no
class TransactionManager {
private:
    int32_t threadId=-1;
    bool commit = false;
    //int64_t currentTransactionId = -1;
    static std::mutex transactionMutex;
    static std::atomic<int64_t> globalTransactionCounter;
    std::vector<std::function<void()>> tasks;
    Session* sessionPtr = nullptr;
public:
    void beginTransaction(std::string username,std::string passwd,int32_t ttl);

    void addUser(std::string newUsername, std::string newPasswd, std::string newEmail, bool useHashing, std::string sessionUsername, std::string sessionPasswd);
    
    void addTupleToTasks( int32_t tableId, std::vector<allVars> data, std::vector<bool> bitmap, std::string sessionUsername, std::string sessionPasswd);

    void addTableToTasks(std::string sessionUsername, std::string sessionPasswd,std::vector<int8_t> types,std::vector<int8_t> typesWithAllowNull,std::vector<std::string> columnNames,int32_t tableId){
        tasks.push_back([this, sessionUsername, sessionPasswd, types, typesWithAllowNull, columnNames, tableId]() {
            addTable(sessionUsername, sessionPasswd, types, typesWithAllowNull, columnNames, tableId);
        });
    }
    void setCommit(){
        this->commit = true;
        this->sessionPtr->setXactionId(getTransactionAndIncrement());
        /*
        tasks.push_back([this]() {
            this->commit = true;
            this->sessionPtr->setXactionId(getTransactionAndIncrement());
        });
        */
    }
    void executeTasks();
    void waitToEndTransaction(){
        if(sessionPtr){
            sessionPtr->stop();
        }
    }
};


void setTablesPath(std::string path);
void setFreeSpaceSize(int32_t size);
void setIsolationLevel(isolationLevel level);
#endif