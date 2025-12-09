#ifndef ADDTRANSACTION_H
#define ADDTRANSACTION_H

#include <cstdint>
#include <iostream>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <thread>
#include <atomic>
#include "../external/bufforing-stm/src/mvcc.h"

// Struktura transakcji dla jednego użytkownika/sesji
struct UserTransaction {
    int64_t transactionId;
    std::thread::id sessionId;  // ID sesji/połączenia
    int64_t userId;             // ID użytkownika
    bool isActive;
    std::vector<std::string> operations;
    std::chrono::system_clock::time_point startTime;
};

// Thread-safe menedżer transakcji
class TransactionManager {
private:
    static std::mutex transactionMutex;
    static std::unordered_map<std::thread::id, UserTransaction> activeTransactions;
    static std::atomic<int64_t> globalTransactionCounter;

public:
    // Rozpoczyna transakcję dla aktualnej sesji/wątku
    static int64_t beginTransaction(int64_t userId);
    
    // Commituje transakcję dla aktualnej sesji
    static bool commitTransaction();
    
    // Abortuje transakcję dla aktualnej sesji
    static bool abortTransaction();
    
    // Pobiera ID transakcji dla aktualnej sesji
    static int64_t getCurrentTransactionId();
    
    // Sprawdza czy sesja ma aktywną transakcję
    static bool hasActiveTransaction();
    
    // Dodaje operację do aktualnej transakcji
    static void addOperation(const std::string& operation);
    
    // Wyświetla wszystkie aktywne transakcje (dla admina)
    static void showAllActiveTransactions();
    
    // Cleanup nieaktywnych transakcji
    static void cleanupInactiveTransactions();
};

// Proste API dla użytkowników
int64_t beginTransaction(int64_t userId = 0);
bool commitTransaction();
bool abortTransaction();
int64_t getCurrentTransactionId();

#endif