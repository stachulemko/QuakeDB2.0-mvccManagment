#include "addTransaction.h"
#include <iostream>
#include <chrono>

// Statyczne zmienne
std::mutex TransactionManager::transactionMutex;
std::unordered_map<std::thread::id, UserTransaction> TransactionManager::activeTransactions;
std::atomic<int64_t> TransactionManager::globalTransactionCounter{1000};

// === IMPLEMENTACJA TransactionManager ===

int64_t TransactionManager::beginTransaction(int64_t userId) {
    std::lock_guard<std::mutex> lock(transactionMutex);
    
    std::thread::id currentThreadId = std::this_thread::get_id();
    
    // Sprawdź czy sesja już ma aktywną transakcję
    if (activeTransactions.find(currentThreadId) != activeTransactions.end()) {
        if (activeTransactions[currentThreadId].isActive) {
            std::cout << "Session already has active transaction: " 
                      << activeTransactions[currentThreadId].transactionId << std::endl;
            return activeTransactions[currentThreadId].transactionId;
        }
    }
    
    // Utworz nową transakcję
    int64_t newTxId = globalTransactionCounter.fetch_add(1);
    
    UserTransaction newTx;
    newTx.transactionId = newTxId;
    newTx.sessionId = currentThreadId;
    newTx.userId = userId;
    newTx.isActive = true;
    newTx.startTime = std::chrono::system_clock::now();
    
    activeTransactions[currentThreadId] = newTx;
    
    std::cout << "Started transaction " << newTxId << " for session " 
              << currentThreadId << " user " << userId << std::endl;
    
    return newTxId;
}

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
