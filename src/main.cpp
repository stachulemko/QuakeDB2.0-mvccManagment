#include "../external/roleModel/src/buser.h"
#include "../external/roleModel/src/sessionManager.h"
#include "../external/bufforing-stm/src/QuakeSharedBuffers.h"
#include "insert.h"
#include <iostream> 

int main(){
    allTable table1(100, new tableHeader(1,0,3,1,0,0,7,100,{0,1,0},{0,1,0},{"col1","col2","col3"}));
    std::cout << "=== QuakeDB User Management System ===\n" << std::endl;
    
    // ===== 1. REJESTRACJA UŻYTKOWNIKÓW (signUp) =====
    std::cout << "--- Rejestracja użytkowników ---" << std::endl;
    
    buser user1(1, "jan_kowalski", "haslo123", "jan@example.com");
    buser user2(2, "anna_nowak", "tajne456", "anna@example.com");
    buser user3(3, "piotr_wisniewski", "qwerty789", "piotr@example.com");
    
    signUp(user1);
    signUp(user2);
    signUp(user3);
    
    // Próba dodania duplikatu
    signUp(user1);  // Powinno zwrócić błąd
    
    // Pokaż zarejestrowanych użytkowników
    showRegisteredUsers();
    
    sleep(1);
    
    // ===== 2. LOGOWANIE UŻYTKOWNIKÓW (logIn) =====
    std::cout << "\n--- Logowanie użytkowników ---" << std::endl;
    
    pid_t pid1 = logIn("jan_kowalski", "haslo123");
    if (pid1 > 0) {
        std::cout << "Jan zalogowany, PID: " << pid1 << std::endl;
    }
    
    pid_t pid2 = logIn("anna_nowak", "tajne456");
    if (pid2 > 0) {
        std::cout << "Anna zalogowana, PID: " << pid2 << std::endl;
    }
    
    // Próba logowania z błędnym hasłem
    pid_t pidFail = logIn("piotr_wisniewski", "zle_haslo");
    
    sleep(1);
    
    // Pokaż aktywne sesje
    showActiveUsers();
    
    // ===== 3. WYKONYWANIE OPERACJI =====
    std::cout << "\n--- Wykonywanie operacji INSERT ---" << std::endl;
    
    // Jan wykonuje INSERT
    std::vector<allVars> data1 = {
        allVars(100),
        allVars("Dane Jana"),
        allVars(42)
    };
    std::vector<bool> bitmap = {false, false, false};
    
    std::string result1 = executeInsert(1,table1,data1, bitmap);
    std::cout << "Jan: " << result1 << std::endl;
    
    // Anna wykonuje INSERT
    std::vector<allVars> data2 = {
        allVars(200),
        allVars("Dane Anny"),
        allVars(99)
    };
    
    std::string result2 = executeInsert(2,table1, data2, bitmap);
    std::cout << "Anna: " << result2 << std::endl;
    
    // COMMIT
    //executeCommand(1, "COMMIT");
    //executeCommand(2, "COMMIT");
    
    sleep(1);
    
    // ===== 4. WYLOGOWANIE (logOut) =====
    std::cout << "\n--- Wylogowanie użytkowników ---" << std::endl;
    
    logOut(1);  // Wyloguj Jana po ID
    logOut("anna_nowak");  // Wyloguj Annę po nazwie
    
    sleep(1);
    
    // Pokaż aktywne sesje (powinno być puste)
    showActiveUsers();
    
    // ===== 5. PONOWNE LOGOWANIE =====
    std::cout << "\n--- Ponowne logowanie ---" << std::endl;
    
    logIn("piotr_wisniewski", "qwerty789");
    
    showActiveUsers();
    
    // Wykonaj operacje jako Piotr
    std::vector<allVars> data3 = {
        allVars(300),
        allVars("Dane Piotra"),
        allVars(77)
    };
    executeInsert(3, table1,data3, bitmap);
    
    //executeCommand(3, "COMMIT");
    
    // Wyloguj Piotra
    logOut(3);
    
    std::cout << "\n=== Koniec demonstracji ===\n" << std::endl;
    table1.showData();
    return 0;
}


