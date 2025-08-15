#include <unistd.h>
#include <stdio.h>
#include <string>
#include <stdlib.h>
#include "tables.h"
#include "page.h"
#include "increment.h"
#ifndef second
#define second 1000000000
#define HALFSECOND 500000000
#endif
#ifndef PCBSTRUCT
#define PCBSTRUCT
#define PCBMAX 20
#define SYSMAX 18
struct PCB {
	int num;	//number this entered the system as
	int occupied;	//either true or false
	pid_t pid;		//process id of this child
	int blocked;		//flag as to whether ps is blocked or not
	int rq;
	int rqTru;
	page pgs[32];
	int eventWaitS;
	int eventWaitN;
	int memRefs;
};
//I have no idea why I did this this way;
char* yesNo(int a){
	std::string y = "yes";
	std::string n = "no";
	return (a== 1? (char*)y.c_str(): (char*)n.c_str());
}
//outputs the PCB table
void PCBOut(FILE* logfile, PCB* psTable, frame* frmTbl){
	int totalRows = PCBMAX;
	fprintf(stdout, "|%-6s|%-10s|\n",
			 "Entry", "PID");
	fprintf(logfile, "|%-6s|%-10s|\n",
			 "Entry", "PID");
	for(int i = 0; i < totalRows; i++){
		fprintf(stdout, "|%-6d|%-10d|\n", 
				i, psTable[i].pid);
		fprintf(logfile, "|%-6d|%-10d|\n", 
				i, psTable[i].pid);
	}
	fprintf(stdout, "|%-14s|%-9s|%-9s|%-9s|%-10s|\n",
			" ", "Occupied", "DirtyBit", "LastRefS",
			"LastRefN");
	fprintf(logfile, "|%-14s|%-9s|%-9s|%-9s|%-10s|\n",
			" ", "Occupied", "DirtyBit", "LastRefS",
			"LastRefN");
	for(int i = 0; i < OSSMEM; i++){
		fprintf(stdout, "|Frame %-8d|%-9s|%-9d|%-9d|%-10d|\n",
			frmTbl[i].ID, yesNo(frmTbl[i].occ), frmTbl[i].dirty, 
			frmTbl[i].LRUSec,frmTbl[i].LRUNan);
		fprintf(logfile, "|Frame %-8d|%-9s|%-9d|%-9d|%-10d|\n",
			frmTbl[i].ID, yesNo(frmTbl[i].occ), frmTbl[i].dirty, 
			frmTbl[i].LRUSec,frmTbl[i].LRUNan);
	}
	for(int i = 0; i < totalRows; i++){
		if(psTable[i].occupied){
			fprintf(stdout, "P%d page table: [", psTable[i].num);
			fprintf(logfile, "P%d page table: [", psTable[i].num);
			for(int j = 0; j< USERMEM ;j++){
				fprintf(stdout, " %d", psTable[i].pgs[j].frmIn);
				fprintf(logfile," %d", psTable[i].pgs[j].frmIn);
			}
			fprintf(stdout, " ]\n");
			fprintf(logfile, " ]\n");
		}
	}
}
//Edits the PCB entry for each process (in and out)
void PCBCreate(PCB *entry, pid_t pid, int sec, int nano, int num){
	entry->num = num;
	entry->occupied = 1;
	entry->pid = pid;
	entry->blocked = entry->memRefs = entry->rq = entry->rqTru = 0;
	entry->eventWaitS = entry->eventWaitN = 0;
	for(int i = 0; i<32; i++){
		createPg(&entry->pgs[i], num-1, i, sec, nano);
	}
}
//PCBBlock sets values for a to-be waiting blocked program
void PCBBlock(PCB *entry){
	entry->blocked = 1-entry->blocked;
}
int entryNum(int n){
	n += 1;
	if(n >= 32){n = 0;};
	return n;
}
void PCBSetReq(PCB* entry, int pg, int truMem){
	entry->rq = pg;
	entry->rqTru = truMem;
}
//updayes rsc counts on the table
//deletes a PCB table entry
void PCBDelete(PCB *entry){
	entry->num = 0;
	entry->occupied = 0;
	entry->pid = 0;
	entry->blocked = entry->memRefs = entry->rq = 0;
	entry->eventWaitS = entry->eventWaitN = 0;
	for(int i = 0; i<32; i++){
		delPg(&entry->pgs[i]);
	}
}
//checks for empty rows in the PCB table
int PCBCheck(PCB* processTable){	
	for(int i = 0; i < PCBMAX; i++){
		if(processTable[i].occupied){
			return 0;
		}
	}
	return 1;
}
void setWait(PCB* processTable, int sec, int nano){
	processTable->eventWaitS = sec;
	processTable->eventWaitN = nano;
}

//sets which resource we want
int msgTrack(PCB* pcb, int msgtr, frame *frm, int* oint, bool *bk,bool * ubk, FILE* log){
	int testPid;	//holds a pid to check if we've looped the entire tbl
	int i = 0;
	//do-while loop to check for processed blocked
	do{
		//loop to next pid
		while(pcb[msgtr].pid == 0){
			msgtr++;
			if(msgtr > 19){
				msgtr = 0;
			}
		}
		//grab the first valid pid we can grab
		if(i == 0){
			testPid = pcb[msgtr].pid;
		}
		//only checks after a testpid has been selected
		else{
			if(testPid == pcb[msgtr].pid){
				*bk = true;
				if(pcb[msgtr].blocked == 1){
					*ubk = false;
				}
				return msgtr;
			}
		}
		if(pcb[msgtr].blocked ==1){
			if(pcb[msgtr].eventWaitS+1 < oint[0] ||
				(pcb[msgtr].eventWaitS <= oint[0] &&
				((pcb[msgtr].eventWaitN + 15000) % second < 
				oint[1]))){
				PCBBlock(&pcb[msgtr]);
				*bk = true;
				*ubk = true;
			}
		}
		i++;
	}while(pcb[msgtr].blocked == 1);
	return msgtr;
}
#endif
