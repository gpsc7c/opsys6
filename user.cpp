#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/msg.h>
#include <errno.h>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>
#include "msgbuffer.h"
#define SHMKEY 779988 //common key
#define BUFFSZ (sizeof(int) * 2)
#ifndef SECOND
#define second 1000000000
#endif
#define QUANTUM 2500
#define TERMED 1
#define TERM 1
int judgeProb(int time,int startS, int timeN, int startN, int *memRefs){
	if(*memRefs >= 1000 && (time-startS >= 2 || 
				(time > startS && timeN >= startN))){
		int prob = rand()%5;
		if(prob == TERMED){return TERM;}
		*memRefs = 0;
	}
	//checks # of supposedly alloc'd 
	return 0;
}
int judgeNextPage(){
	return (rand()%32);
}
int main(int argc, char** argv) {
	//setup for time to live and pids
	//int timeQuantum = std::stoi(argv[1]);
	pid_t user, oss;
	oss = getppid();
	user = getpid();
	//msgqueue setup
	msgbuffer buf;
	buf.mtype = 1;
	int msqid = -2;	   //message queue ID. 
	key_t key;
	//get a key for the msg queue
	if ((key = ftok("msgq.txt", 1)) == -1){
		perror("ERROR:user.cpp:main:\n ftok error\n");
		exit(1);
	}
	//message queue setup
	if ((msqid = msgget(key, PERMS)) == -1){
		perror("ERROR:user.cpp:main:\n msgget error\n");
		exit(1);
	}
	//get shared memory block
	int shmid = shmget(SHMKEY, BUFFSZ, 0777);
	if(shmid == -1){
		fprintf(stderr, "ERROR: user.cpp: main:\n"
				" Error in shmget.\n");
	}
	//attach to shared memory
	int * wint = (int*)(shmat(shmid, 0, 0));
	if(wint <= 0){
		fprintf(stderr, "ERROR: user.cpp: main:\n"
				" Error, shm attach failed");
	}
	//take actions
	fprintf(stdout, "User PID:%d PPID:%d SysClockS: %d SysClockNano: "
			"%d--Just starting\n", user, oss, wint[0], wint[1]);
	bool done = false;
	int TTR = -1;  //Time to run (this time)
	//while the clock is still going, gain permission to check, then
	srand(user);
	int memRefs = 0;
	int startS = wint[0];
	int startN = wint[1];

	while(!done){
		//msgQ usage
		if(msgrcv(msqid, &buf, sizeof(msgbuffer), getpid(), 0) == -1){
			perror("ERROR:user.cpp:main:\n "
					"failed to receive msg from oss.");
			exit(TTR);
		}
		//checks to see whether we are continuing, 
		done = judgeProb(wint[0], startS, wint[1], startN, &memRefs);
		buf.termData = done;
		buf.rscData = judgeNextPage();
		buf.mtype = oss;
		if(msgsnd(msqid,&buf,sizeof(msgbuffer)-sizeof(long), 0) 
				== -1){
			perror("ERROR:user.cpp:main:\n "
				"failed to send msg to oss.");
			exit(1);
		}
		//msgQ usage
		if(done){
			fprintf(stdout, 
			"User PID:%d PPID:%d SysClockS: %d SysClockNano: "
			"%d--Terminating\n", user, oss, wint[0], wint[1]);
			exit(0);
		}
		if(msgrcv(msqid, &buf, sizeof(msgbuffer), getpid(), 0) == -1){
			perror("ERROR:user.cpp:main:\n "
					"failed to receive msg from oss.");
			exit(TTR);
		}
		memRefs++;
	}
	exit(1);
}
