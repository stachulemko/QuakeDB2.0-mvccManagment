#include "../external/roleModel/src/buser.h"
#include "addTransaction.h"
#include "../external/bufforing-stm/src/QuakeSharedBuffers.h"
#include "../external/memory-mgmt/src/allTuple.h"
#include "insert.h"
#include <iostream> 

int main(){
    //std::vector<allVars> rowData = { allVars(int32_t(123)), allVars(std::string("Sample Data")), allVars(double(45.67)) };
    initSharedBuffers(3);
    setTablesPath("/home/stas/dev/QuakeDB2.0-mvccManagment/dataTest");
    ShareBuffer *buffer = new ShareBuffer();
    buffer->tableId = 1;
    buffer->blockNum = -1;   // you have to set -1 to work
    block8kb* block = new block8kb(8000,1,0,0,0,0,0);
    //tuple* tupleData = new tuple();
    //tupleData->setData(1,-1, INSERT, -1, -1, true, 1, {false, false, false}, { 123, "Sample Data", 457});
    //block->addData(*tupleData);
    //buffer->blockPtr = block;
    //addTupleToBuffer
    //bool flag = addToFreeSlot(buffer);
    //buffers->push_back(buffer);
    TransactionManager txManager;
    txManager.beginTransaction("adminQkDB","Quake17",1000);
    
    
    //addTableToTasks("adminQkDB","Quake17",{4,5,4},{1,2,3},{"col1","col2","col3"},32);
    /*
    TransactionManager txManager;
    txManager.addTableToTasks("adminQkDB","Quake17",{1,2,3},{1,2,3},{"col1","col2","col3"},32);
    txManager.addTupleToTasks(1, { 123, "Sample Data", 457 }, {false, false, false}, "adminQkDB","Quake17");
    //txManager.endSessionTask("adminQkDB","Quake17");
    //std::cout<<"Before beginTransaction\n";
    txManager.beginTransaction("adminQkDB","Quake17",5);
    //txManager.setCommit();
    txManager.waitToEndTransaction();
    */


    //std::this_thread::sleep_for(std::chrono::milliseconds(500));
    //std::cout<<"buffers size: "<<buffers->size()<<"\n";
    /*
    if (buffers->back() && buffers->back()->blockPtr) {
        buffers->back()->blockPtr->showData();
    }
    
    for (auto buffer : *buffers) {
        if (!buffer) {
            continue;
        }
        if(buffer->tableId==32){
            std::cout<<"Found tableId 32\n";
            if (buffer->tableHeaderPtr) {
                buffer->tableHeaderPtr->showData();
            }
        }
    }
    */
   //std::cout << "\n=== NON-EMPTY BUFFERS ===\n";
   /*
    for (size_t i = 0; i < buffers->size(); i++) {
        ShareBuffer* buf = (*buffers)[i];
        if (buf && (buf->blockPtr || buf->tableHeaderPtr)) {
            std::cout << "[" << i << "] tableId=" << buf->tableId << "\n";
            if (buf->blockPtr) {S
                std::cout << "  Block data:\n";
                buf->blockPtr->showData();
            }
            if (buf->tableHeaderPtr) {
                std::cout << "  TableHeader data:\n";
                buf->tableHeaderPtr->showData();
            }
        }
    }
    */
    
    
    return 0;
    
}


