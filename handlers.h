//handle the alarm
#ifndef HANDLERS
#define HANDLERS
#include "textOut.h"
int shmgtchk(int key, size_t sz, FILE* logfile){
	int id = shmget(key, sz, 0777 | IPC_CREAT);
	if(id == -1){
		fprintf(stderr, "ERROR: oss.cpp: main:\n"
				" Error in shmget.\n");
		perror("shmget:");
		fclose(logfile);
		exit(-1);
	}
	return id;
}
//handler for trying to escape/exit.
void signalHandler(int sig){
	//interrupt signal
	if(sig == SIGINT){
		fprintf(stderr, "Signal Handler: Interrupt signal sent.\n");
	}
	//time signal
	else{
		fprintf(stderr, "Signal Handler:\n"
			" Too much time passed before all workers returned.\n");
	}
	int shmid = shmget(SHMKEY, BUFFSZ, 0777);
	if(shmid == -1){
		fprintf(stderr, "ERROR: signalHandler:\n"
				" Error in shmget. "
				"shared memory must be deleted separately\n");
	}
	//attach the pointer to the shared block
	int * oint = (int*)(shmat(shmid, 0, 0));
	if(oint <= 0){
		fprintf(stderr, "ERROR: signalHandler:\n"
				" Error, shm attach failed, "
				"shared memory must be deleted separately\n");
	}
	shmdt(oint);//detach from shared memory pointer
	shmctl(shmid, IPC_RMID, NULL);//free shared memory
	for(int i = 0; i < PCBMAX; i++){
		if(psTable[i].pid !=0){
			kill(psTable[i].pid, SIGKILL);
		}
	}
}
//typical arg handler
std::string* argHandler(int argc, char** argv){
	signal(SIGINT, signalHandler);	//signal handler for 
						//interrupt (ctrl-c)
	signal(SIGALRM, signalHandler);//signal handler for 60 sec alarm
	if(argc > 7){
		fprintf(stderr, "Too many arguments\n");
		help();
		return NULL;
	}
	int option;
	//REMEMBER TO CHANGE BASE CASES BACK
	std::string baseCase[] = {"7", "5", "2", "logfile.txt"};
	int maxCustomArgs = 4;
	std::string* args = new std::string [maxCustomArgs];
	for(int i = 0; i < 4; i++){
		args[i] = baseCase[i];
	}
	while((option = getopt(argc, argv, "hn:s:i:f:")) != -1){
		switch(option){
			case 'h':
				help();
				return NULL;
				break;
			case 'n':
				args[0] = optarg;
				break;
			case 's':
				args[1] = optarg;
				break;
			case 'i':
				args[2] = optarg;
				break;
			case 'f':
				args[3] = optarg;
				break;
			default:
				fprintf(stderr, "ERROR: oss.cpp: argHandler:\n"
						"Incorrect invocation.\nPlease"
						" view the help manual\n");
				help();
				return NULL;
				break;
		}
	}
	return args;
}
#endif
