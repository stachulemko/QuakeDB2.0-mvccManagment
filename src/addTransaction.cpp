#include "addTransaction.h"
#include <sstream>
#include <regex>

int32_t freeSpaceSize=4096;
std::mutex TransactionManager::transactionMutex;
std::vector<int32_t> activeTransactions;
std::string tablesPath;
pthread_mutex_t cmdMutex = PTHREAD_MUTEX_INITIALIZER;
isolationLevel currentIsolationLevel = READ_COMMITTED;

// Parsowanie stringa do vectora int8_t np. "{1,2,3}"
static std::vector<int8_t> parseIntVector(const std::string& str) {
    std::vector<int8_t> result;
    std::string s = str;
    s.erase(std::remove(s.begin(), s.end(), '{'), s.end());
    s.erase(std::remove(s.begin(), s.end(), '}'), s.end());
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) {
        result.push_back(static_cast<int8_t>(std::stoi(item)));
    }
    return result;
}

// Parsowanie vectora stringów np. {"col1","col2","col3"}
static std::vector<std::string> parseStringVector(const std::string& str) {
    std::vector<std::string> result;
    std::regex re(R"(\"([^\"]+)\")");
    std::sregex_iterator it(str.begin(), str.end(), re);
    std::sregex_iterator end;
    while (it != end) {
        result.push_back((*it)[1]);
        ++it;
    }
    return result;
}

// Parsowanie vectora bool np. "{false, false, false}"
static std::vector<bool> parseBoolVector(const std::string& str) {
    std::vector<bool> result;
    std::string s = str;
    s.erase(std::remove(s.begin(), s.end(), '{'), s.end());
    s.erase(std::remove(s.begin(), s.end(), '}'), s.end());
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) {
        item.erase(0, item.find_first_not_of(" \t"));
        item.erase(item.find_last_not_of(" \t") + 1);
        result.push_back(item == "true");
    }
    return result;
}

// Parsowanie vectora allVars np. { 123, "Sample Data", 457 }
static std::vector<allVars> parseAllVarsVector(const std::string& str) {
    std::vector<allVars> result;
    std::string s = str;
    s.erase(std::remove(s.begin(), s.end(), '{'), s.end());
    s.erase(std::remove(s.begin(), s.end(), '}'), s.end());
    
    std::regex re(R"(\"[^\"]+\"|[0-9]+)");
    std::sregex_iterator it(s.begin(), s.end(), re);
    std::sregex_iterator end;
    while (it != end) {
        std::string val = (*it)[0];
        if (val[0] == '"') {
            result.push_back(allVars(val.substr(1, val.size() - 2)));
        } else {
            result.push_back(allVars(std::stoi(val)));
        }
        ++it;
    }
    return result;
}

struct CommandArgs {
    TransactionManager* txManager;
    std::string command;
};

static void* executeCommand(void* arg) {
    CommandArgs* args = static_cast<CommandArgs*>(arg);
    TransactionManager* txManager = args->txManager;
    std::string cmd = args->command;
    
    // Bez mutex - operacje wykonują się równolegle
    
    // addTableToTasks("user","pass",{1,2,3},{1,2,3},{"col1","col2","col3"},32) - wykonuje od razu
    if (cmd.find("addTableToTasks") == 0) {
        std::regex re(R"(addTableToTasks\s*\(\s*\"([^\"]+)\"\s*,\s*\"([^\"]+)\"\s*,\s*(\{[^\}]+\})\s*,\s*(\{[^\}]+\})\s*,\s*(\{[^\}]+\})\s*,\s*(\d+)\s*\))");
        std::smatch match;
        if (std::regex_search(cmd, match, re)) {
            std::string user = match[1];
            std::string pass = match[2];
            std::vector<int8_t> types = parseIntVector(match[3]);
            std::vector<int8_t> typesNull = parseIntVector(match[4]);
            std::vector<std::string> cols = parseStringVector(match[5]);
            int32_t tableId = std::stoi(match[6]);
            
            // Wykonaj od razu zamiast dodawać do tasków
            addTable(user, pass, types, typesNull, cols, tableId);
            std::cout << "[OK] addTableToTasks executed (parallel)\n";
        } else {
            std::cout << "[ERROR] Invalid addTableToTasks syntax\n";
        }
    }
    // addTupleToTasks(1, { 123, "Sample Data", 457 }, {false, false, false}, "user","pass") - wykonuje od razu
    else if (cmd.find("addTupleToTasks") == 0) {
        std::regex re(R"(addTupleToTasks\s*\(\s*(\d+)\s*,\s*(\{[^\}]+\})\s*,\s*(\{[^\}]+\})\s*,\s*\"([^\"]+)\"\s*,\s*\"([^\"]+)\"\s*\))");
        std::smatch match;
        if (std::regex_search(cmd, match, re)) {
            int32_t tableId = std::stoi(match[1]);
            std::vector<allVars> data = parseAllVarsVector(match[2]);
            std::vector<bool> bitmap = parseBoolVector(match[3]);
            std::string user = match[4];
            std::string pass = match[5];
            
            // Wykonaj od razu zamiast dodawać do tasków
            addTuple(tablesPath, tableId, data, bitmap, user, pass);
            std::cout << "[OK] addTupleToTasks executed (parallel)\n";
        } else {
            std::cout << "[ERROR] Invalid addTupleToTasks syntax\n";
        }
    }
    // commit
    else if (cmd.find("commit") == 0 || cmd.find("setCommit") == 0) {
        txManager->setCommit();
        std::cout << "[OK] commit set\n";
    }
    // run - wykonaj wszystkie zaległe taski (jeśli są)
    else if (cmd.find("run") == 0) {
        txManager->executeTasks();
        std::cout << "[OK] tasks executed\n";
    }
    // showBuffers - wypisz zawartość buforów
    else if (cmd.find("showBuffers") == 0 || cmd.find("show") == 0) {
        std::cout << "\n=== NON-EMPTY BUFFERS ===\n";
        for (size_t i = 0; i < buffers->size(); i++) {
            ShareBuffer* buf = (*buffers)[i];
            if (buf && (buf->blockPtr || buf->tableHeaderPtr)) {
                std::cout << "[" << i << "] tableId=" << buf->tableId << "\n";
                if (buf->blockPtr) {
                    std::cout << "  Block data:\n";
                    buf->blockPtr->showData();
                }
                if (buf->tableHeaderPtr) {
                    std::cout << "  TableHeader data:\n";
                    buf->tableHeaderPtr->showData();
                }
            }
        }
        std::cout << "=========================\n";
    }
    else {
        std::cout << "[ERROR] Unknown command: " << cmd << "\n";
    }
    
    delete args;
    return nullptr;
}

void TransactionManager::executeTasks() {
    std::lock_guard<std::mutex> lock(transactionMutex);
    LOG_DEBUG(tasks.size() << " tasks to execute\n");
    for (auto& task : tasks) {
        if (task) {
            LOG_DEBUG("Executing task\n");
            task();
        }
    }
    tasks.clear();
}

/* OLD beginTransaction - zakomentowane
void  TransactionManager::beginTransaction(std::string username,std::string passwd,int32_t ttl) {
    std::lock_guard<std::mutex> lock(transactionMutex);
    std::pair<int32_t, Session*> sessionPair = startSession(username, passwd, ttl, getTransactionAndIncrement(),tablesPath);
    sessionPtr = sessionPair.second;
    threadId = sessionPair.first;
    activeTransactions.push_back(threadId);
    auto it = std::find(activeTransactions.begin(), activeTransactions.end(), threadId);
    if (it != activeTransactions.end()) {
        LOG_DEBUG(tasks.size()<<" tasks to execute\n");
        for (auto& task : tasks) {
            if (task) {
                LOG_DEBUG("Executing task in transaction for thread ID "<<threadId<<"\n");
                task(); 
                
            }
        }
        tasks.clear();
    }
    else{
        LOG_DEBUG("Transaction already active for current session");
        return;
    }
    
}
*/


// NEW beginTransaction - z CLI i pthread
void TransactionManager::beginTransaction(std::string username, std::string passwd, int32_t ttl) {
    std::pair<int32_t, Session*> sessionPair = startSession(username, passwd, ttl, getTransactionAndIncrement(), tablesPath);
    sessionPtr = sessionPair.second;
    threadId = sessionPair.first;
    activeTransactions.push_back(threadId);
    
    std::cout << "\n=== QuakeDB Transaction CLI ===\n";
    std::cout << "Commands:\n";
    std::cout << "  addTableToTasks(\"user\",\"pass\",{1,2,3},{1,2,3},{\"col1\",\"col2\"},32)\n";
    std::cout << "  addTupleToTasks(1,{123,\"data\",457},{false,false,false},\"user\",\"pass\")\n";
    std::cout << "  commit\n";
    std::cout << "  run\n";
    std::cout << "  show / showBuffers\n";
    std::cout << "  exit\n";
    std::cout << "================================\n\n";
    
    std::string line;
    std::cout << "tx> ";
    
    while (std::getline(std::cin, line)) {
        line.erase(0, line.find_first_not_of(" \t\n\r"));
        line.erase(line.find_last_not_of(" \t\n\r") + 1);
        
        if (line.empty()) {
            std::cout << "tx> ";
            continue;
        }
        
        if (line == "exit" || line == "quit") {
            std::cout << "Exiting transaction...\n";
            break;
        }
        
        pthread_t thread;
        CommandArgs* args = new CommandArgs();
        args->txManager = this;
        args->command = line;
        
        if (pthread_create(&thread, nullptr, executeCommand, args) != 0) {
            std::cerr << "[ERROR] Failed to create thread\n";
            delete args;
        } else {
            // Detach - wątek działa równolegle, nie czekamy na niego
            pthread_detach(thread);
        }
        
        std::cout << "tx> ";
    }
}

/*
bool TransactionManager::commitTransaction() {
    std::lock_guard<std::mutex> lock(transactionMutex);
    
    std::thread::id currentThreadId = std::this_thread::get_id();
    
    auto it = activeTransactions.find(currentThreadId);
    if (it == activeTransactions.end() || !it->second.isActive) {
        std::cout << "No active transaction found for current session" << std::endl;
        return false;
    }
    
    int64_t txId = it->second.transactionId;
    
    // Tutaj wykonaj commit logic (flush do dysku, aktualizuj MVCC, itp.)
    std::cout << "Committing transaction " << txId << " with " 
              << it->second.operations.size() << " operations" << std::endl;
    
    // Oznacz jako nieaktywną (można też usunąć)
    it->second.isActive = false;
    activeTransactions.erase(it);
    
    return true;
}

bool TransactionManager::abortTransaction() {
    std::lock_guard<std::mutex> lock(transactionMutex);
    
    std::thread::id currentThreadId = std::this_thread::get_id();
    
    auto it = activeTransactions.find(currentThreadId);
    if (it == activeTransactions.end() || !it->second.isActive) {
        std::cout << "No active transaction found for current session" << std::endl;
        return false;
    }
    
    int64_t txId = it->second.transactionId;
    
    // Tutaj wykonaj rollback logic
    std::cout << "Aborting transaction " << txId << std::endl;
    
    it->second.isActive = false;
    activeTransactions.erase(it);
    
    return true;
}

int64_t TransactionManager::getCurrentTransactionId() {
    std::lock_guard<std::mutex> lock(transactionMutex);
    
    std::thread::id currentThreadId = std::this_thread::get_id();
    
    auto it = activeTransactions.find(currentThreadId);
    if (it != activeTransactions.end() && it->second.isActive) {
        return it->second.transactionId;
    }
    
    return -1; // Brak aktywnej transakcji
}

bool TransactionManager::hasActiveTransaction() {
    return getCurrentTransactionId() != -1;
}

void TransactionManager::addOperation(const std::string& operation) {
    std::lock_guard<std::mutex> lock(transactionMutex);
    
    std::thread::id currentThreadId = std::this_thread::get_id();
    
    auto it = activeTransactions.find(currentThreadId);
    if (it != activeTransactions.end() && it->second.isActive) {
        it->second.operations.push_back(operation);
    }
}

void TransactionManager::showAllActiveTransactions() {
    std::lock_guard<std::mutex> lock(transactionMutex);
    
    std::cout << "\n=== ACTIVE TRANSACTIONS ===" << std::endl;
    for (const auto& [sessionId, tx] : activeTransactions) {
        if (tx.isActive) {
            std::cout << "TX ID: " << tx.transactionId 
                      << ", User: " << tx.userId 
                      << ", Session: " << sessionId 
                      << ", Operations: " << tx.operations.size() << std::endl;
        }
    }
    std::cout << "==========================\n" << std::endl;
}

// === PROSTE API ===

int64_t beginTransaction(int64_t userId) {
    return TransactionManager::beginTransaction(userId);
}

bool commitTransaction() {
    return TransactionManager::commitTransaction();
}

bool abortTransaction() {
    return TransactionManager::abortTransaction();
}

int64_t getCurrentTransactionId() {
    return TransactionManager::getCurrentTransactionId();
}

*/
void TransactionManager::addUser(std::string newUsername, std::string newPasswd, std::string newEmail, bool useHashing, std::string sessionUsername, std::string sessionPasswd){
    addBuser(newUsername, newPasswd, newEmail, useHashing, sessionUsername, sessionPasswd);
}

void TransactionManager::addTupleToTasks(int32_t tableId, std::vector<allVars> data, std::vector<bool> bitmap, std::string sessionUsername, std::string sessionPasswd){
    tasks.push_back([tableId, data, bitmap, sessionUsername, sessionPasswd]() {
        addTuple(tablesPath, tableId, data, bitmap, sessionUsername, sessionPasswd);
    });
}

void setTablesPath(std::string path){
    tablesPath = path;
}
void setFreeSpaceSize(int32_t size){
    freeSpaceSize = size;
}

void setIsolationLevel(isolationLevel level){
    currentIsolationLevel = level;
}