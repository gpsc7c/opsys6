#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include <iostream>
#include <string>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/msg.h>
#include <errno.h>
#include <time.h>
#define SHMTWO 889977
#define SHMKEY 779988 //common key
#define BUFFSZ (sizeof(int) * 2)
#include "tables.h"
#include "textOut.h"
#include "handlers.h"
#include "increment.h"
#include "msgbuffer.h"

int main(int argc, char** argv){
	std::string* args;
	args = argHandler(argc, argv);
	if(args == NULL){
		return 0;
	}
	//convert args data to usable ints before it is used in forks and user
	int childNum = std::stoi(args[0]);	//total number of children
	int childMax = std::stoi(args[1]);	//child maximum at a time
	if(childMax > SYSMAX && childNum > SYSMAX){
		fprintf(stderr, "ERROR:oss.cpp:main:\n"
				"Attempting to run too many processes\n"
				"The table holds a maximum of %d, and"
				" needs space to manouevre them.\n", PCBMAX);
		exit(1);
	}
	//child spawning interval
	int intervalN = (std::stoi(args[2])*1000000);
	std::string logName = args[3];//name of logfile
	int unlaunched = childNum;  //counter for processes yet to be launched
	int currentLaunched = 0;   //tracks current active programs
	int stat, prevSec, prevNano;//tracking variables for previous 
				    //information and status
	//declarations for variables used in loops
	FILE *logfile = fopen(logName.c_str(), "wa");
	if(logfile == NULL){
		perror("ERROR:oss.cpp:main\n Error opening file");
		return 1;
	}
	//initializes frames table
	setFrames(frmTable, OSSMEM);
	///////////////msg buffer setup//////////////
	msgbuffer buf1;
	int msqid;
	key_t key;
	system("touch msgq.txt");

	//get a key for the msg queue
	if ((key = ftok("msgq.txt", 1)) == -1){
		perror("ERROR:oss.cpp:main:\n ftok\n");
		fclose(logfile);
		exit(1);
	}
	//message queue setup
	if ((msqid = msgget(key, PERMS | IPC_CREAT)) == -1){
		perror("ERROR:oss.cpp:main:\n msgget error\n");
		fclose(logfile);
		exit(1);
	}
	//declaration of variables necessary for the working part of the
	//process and executing the workers.
	pid_t childPid, termPid;
	childPid = termPid = 1;
	char progName[] = "./user";
	//gets the shared memory block
	int shmid = shmgtchk(SHMKEY, BUFFSZ, logfile);
	//int shmid2 = shmgtchk(SHMTWO, BUFFSZ, logfile);
	//attach the pointer to the shared block
	int * oint = (int*)(shmat(shmid, 0, 0));
	if(oint <= 0){
		perror("ERROR: oss.cpp: main:\n Error, shm attach failed:\n");
		fclose(logfile);
		shmctl(shmid, IPC_RMID, NULL);//free shared memory	
		return 1;
	}
	//seconds and nanoseconds
	oint[0] = oint[1] = prevSec = prevNano = 0;
	
	alarm(5);
	
	//trackers for mem accesses per second
	double aMAPS;
	double totalAxs;
	double totalFaults;


	//set seed
	time_t seed;
	seed = time(NULL);
	srand(seed);
	int msgTracker = 0;	//iterator for keeping track of who to send
				//msgs to
	int pageNum = -1;	//tracks the page we last accessed
	int* loc = (int*)malloc(sizeof(int));	//variable to track our current
	*loc = 0;				//frame
	PCBOut(logfile, psTable, frmTable);
	do{	
		//checks for space in table and amount of time passed 
		//being sufficient
		int emptyTable = PCBCheck(psTable);
		int ivlGood = intervalCheck(oint[0], oint[1], 
				prevSec, prevNano, 0, intervalN);
		//check to see if we're below max concurrent workers, 
		//we still need to launch more and either the table 
		//is empty or enough time has passed
		if((currentLaunched < childMax && unlaunched > 0) 
				&& (ivlGood || emptyTable)){
			//ANY OSS NECESSARY RANDOM NUMS GO HERE FOR NOW
			//arguments for forked process
			char* uArgs[] = {progName}; 
			childPid = fork(); //Child splits from parent here
			//on success exec, on fail error
			if(childPid == 0){
				//being called w/ placeholder for now
				execl(uArgs[0],uArgs[0], NULL);
			}
			if(childPid == -1){
				fprintf(stderr, "ERROR: oss.cpp: main:\n"
						" Failed to fork.\n");
			}
			//entry into PCB behavior
			int i = 0;	
			//check until unoccupied
			while(psTable[i].occupied && i != PCBMAX){
				++i;
			}
			//outputs logs and creates a new PCB entry, 
			//then enqueues it
			PCBCreate(&psTable[i], childPid, oint[0], oint[1],
					childNum - (unlaunched -1));
			//checks if its time to terminate
			if(childNum - (unlaunched - 1) >= 100){
				fprintf(stderr, "ERROR: oss.cpp: too many "
						"processes (>100) entered "
						"system, terminating");
				alarm(0);
			}	
			//set time for interval
			prevSec = oint[0];	
			prevNano = oint[1];
			//increments counters
			++currentLaunched;
			--unlaunched;			
		}
		bool isTerm = false;
		int truMemVal;
		//check if anyone is in the system
		if(currentLaunched != 0){
			//increment clock and check for deadlock if necessary
			//check too see if a ps can be unblocked and
			//who can have a msg sent to them
			//CHECK EVENT WAIT to see if process
			bool blocked = false;
			bool unblocked = true;
			msgTracker = msgTrack(psTable, msgTracker,
				       frmTable, oint, &blocked, &unblocked,
				       logfile);
			//cycle time until someone can be unblocked
			while(!unblocked){
				aMAPS =
				incrementClock(oint,psTable,frmTable,
					   1000,logfile, aMAPS, totalAxs);
				msgTracker = msgTrack(psTable, msgTracker,
				       frmTable, oint, &blocked, &unblocked,
				       logfile);
			}
			buf1.mtype = psTable[msgTracker].pid;
			//set dirty bit, find an empty or the LRU page to fit
			//the page that faulted in, log and continue, 
			if(blocked){
				totalAxs += 1;
				int *dirt = (int*)malloc(sizeof(int));//tracks
				//dirty bit, unnecessary in retrospect
				psTable[msgTracker].pgs[psTable[msgTracker].rq] = findPage(frmTable, 
					psTable[msgTracker].pgs[psTable[msgTracker].rq],
				       	oint, dirt, loc);
				//reset event wait
				setWait(&psTable[msgTracker], 0, 0);
				outLogSwap(logfile,*loc,psTable[msgTracker].num,
					      psTable[msgTracker].rq,
					      psTable[msgTracker].rqTru,
					      frmTable[*loc].dirty);
				//allow program to continue
				if(msgsnd(msqid, &buf1, 
					sizeof(msgbuffer)-sizeof(long),0)==-1){
					printf("Err: sending msg to child %d\n",
						psTable[msgTracker].pid);
					exit(2);
				}
				//increment time for page swap based on if
				//written to
				if(*dirt == 1){
					aMAPS =
					incrementClock(oint, psTable,frmTable,
						22100, logfile, aMAPS,totalAxs);
				}
				else{
					aMAPS =
					incrementClock(oint,psTable,frmTable,
						10000,logfile,aMAPS,totalAxs);
				}				
				//IF event wait has come up, make it ready
				//give process an empty frame if it exists
				//if no free frame, give it the frame LRU
				//set its LRU bit to the current time
			}
			*loc = -1;	//reset current frame tracker
			//sends and receives message
			outLogSnd(logfile, msgTracker, 
					psTable[msgTracker].pid, oint[0], 
					oint[1]);
			if (msgsnd(msqid, &buf1, 
				sizeof(msgbuffer)-sizeof(long), 0) == -1){
				printf("Error sending message to child %d\n",
						psTable[msgTracker].pid);
				exit(2);
			}
			if(msgrcv(msqid, &buf1, sizeof(msgbuffer), getpid(), 0)
					==-1){		
				perror("ERROR: oss.cpp: main:\n "
						"Error receiving msg\n");
				exit(1);
			}
			aMAPS = incrementClock(oint, psTable,frmTable,100,
					logfile,aMAPS,totalAxs);
			//set values so term and rsc data can be changed
			isTerm = buf1.termData;	
			pageNum = buf1.rscData;
			//generate the true memory value of the access
			truMemVal = trueMemVal(pageNum, logfile);
			//set data for send to user
			buf1.termData = 0;
			buf1.rscData = -1;
			bool yn; //yes/no is the frame in the current pool
			yn=chkFrames(frmTable,psTable[msgTracker].pgs[pageNum], 			loc);
			bool rw = chooseDirt(frmTable, *loc);
			outLogRW(logfile,psTable[msgTracker].num,
					truMemVal,oint,
					(int)rw); 
			//if the page is already in the frame
			if(yn){
				totalAxs += 1;
				buf1.mtype = psTable[msgTracker].pid;
				//IF THIS IS 
				//UPDATE TIMESTAMP and maybe dirty bit
				aMAPS = incrementClock(oint,psTable,frmTable,
						14000,logfile,aMAPS,totalAxs);
				//Send message back
				if (msgsnd(msqid, &buf1, 
					sizeof(msgbuffer)-sizeof(long),0)==-1){
					printf("Err: sending msg to child %d\n",
						psTable[msgTracker].pid);
					exit(2);
				}
			}
			outLogGrnt(logfile,*loc,truMemVal,oint,
					rw);
			//if the page is not in frame nad needs to be blocked
			if(!yn){
				totalFaults += 1;
				//block the process for the predetermined
				//time and log the requests
				PCBBlock(&psTable[msgTracker]);
				setWait(&psTable[msgTracker], oint[0], oint[1]);
				PCBSetReq(&psTable[msgTracker],pageNum,
						truMemVal);
				//remove from ready queue
			}
			//terminate child program
			if(isTerm){
				outLogTerm(logfile, msgTracker, 
						psTable[msgTracker].pid, 
						oint[0], oint[1]);
				//RELEASE ALL FRAMES
				for(int i = 0; i< USERMEM;i++){
					frmClear(frmTable, &psTable[msgTracker].pgs[i]);
				}
				PCBDelete(&psTable[msgTracker]);
				waitpid(-1, &stat, WNOHANG);
				currentLaunched--;
			}
			//update all parts of the PCB
			msgTracker++;
		}
	}while(unlaunched > 0 || currentLaunched != 0);
	//once all remaining children finish
	if(msgctl(msqid, IPC_RMID, NULL) == -1){
		perror("ERROR: oss.cpp: main:\n "
			"msgctl to get rid of queue in parent failed.\n");
		exit(2);
	}
	fprintf(logfile, "Memory Accesses per second was %f.\n",aMAPS);
	fprintf(logfile, "Page faults per memory access was %f.\n",
			(totalAxs/totalFaults));
	fprintf(stdout, "Memory Accesses per second was %f.\n",aMAPS);
	fprintf(stdout, "Page faults per memory access was %f.\n",
			(totalAxs/totalFaults));
	shmdt(oint);//detach from shared memory pointer
	shmctl(shmid, IPC_RMID, NULL);//free shared memory
	fclose(logfile);
	return 0;
}
