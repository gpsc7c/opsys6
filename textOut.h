#include <stdio.h>
#include <string>
#include "PCB.h"
#include "tables.h"
#include "page.h"
#ifndef TEXTOUTOSS
#define TEXTOUTOSS
//help, could probably be in an "oss_utils" header file along with the PCB related files
void help(){
	printf("Purpose is to fork several executables [user_proc] off of\n"
			"initial executable [oss]. This is to be done on a\n"
			"timer, synched between OSS, which increments the\n"
			"timer, and the workers, who read the timer via a\n"
			"message passing system. The two synchronize a\n"
			"resource table which is simulated as a set of shared\n"
		        "resources between all programs, if a resource is\n"
			"unavailable, it is skipped. If, at deadlock check\n"
			"time, it is proven that a/multiple programs can't\n"
			"resolve, oss will kill users until all other users\n"
			"can resolve."
		"-h: Help command, view the help instructions,\n"
		"    Which is what you are viewing right now.\n"
		"-n: This number will indicate how many child\n"
		"    programs will be launched in total.\n"
		"-s: This number will indicate how many child\n"
		"    programs will be active simultaneously.\n"
		"-i: Interval in milliseconds between forking new\n"
	        "    worker processes.\n"
		"-v: Sets the program to run in verbose mode, which\n"
		"    outputs more information to the output logfile.\n"
		"-f: File name for the oss processes' log output\n"
	"Defaults for each argument: -n:5, -s:4, -i:1, -f:logfile.txt\n");
}
//outputs when user requests a resource
void outLogRcv(FILE* log, int msgTracker, int pid, int rs, int sec, int nano){
	fprintf(log, "USER_PROC: user P%d, PID %d, requesting R%d "
			"at time %d:%d\n", msgTracker, pid, rs, sec, nano);
}
//outputs when a user is messaged
void outLogSnd(FILE* log, int msgTracker, int pid, int sec, int nano){
	fprintf(log, "OSS: messaging user P%d, "
		"PID %d, at time %d:%d\n", msgTracker, pid, sec, nano);
}
//outputs when a user terminates at its own request
void outLogTerm(FILE* log, int psid, int pid, int sec, int nano){
	fprintf(log, "OSS: terminating user P%d, "
		"PID %d, at time %d:%d\n", psid, pid, sec, nano);
}
//same, but without pid
void outLogTerm(FILE* log, int pid, int sec, int nano){
	fprintf(log, "OSS: terminating user "
		"PID %d, at time %d:%d\n", pid, sec, nano);
}
//selects whether the program is reading or writing and outputs that
void outLogRW(FILE* log,int pcbnum,int mem, int *time, int dirt){
	std::string mode = "read";
	if(dirt){
		mode = "write";
	}
	fprintf(log, "OSS: P%d requests %s action on address %d at %d:%d\n",
			pcbnum, mode.c_str(), mem, time[0], time[1]); 
}
//outputs when memory is granted without issue
void outLogGrnt(FILE* log, int loc, int mem, int *time, int dirty){
	if(loc == -1){
		fprintf(log, "OSS: Address %d not in frame, pagefault.\n", mem);
		return;
	}
	std::string mode = "giving";
	if(dirty){
		mode = "writing";
	}
	fprintf(log, "OSS: Address %d in frame %d, "
			"%s data to frame at time %d:%d\n",
			mem, loc, mode.c_str(), time[0], time[1]);
}
//outputs when memory is granted in a post-pagefault swap
void outLogSwap(FILE* log, int frmLoc, int pcb, int pg, int mem, int dirt){
	std::string mode = "read was granted for";
	fprintf(log, "OSS: Clearing frame %d and swapping in P%d page %d\n",
			frmLoc, pcb, pg);
	if(dirt){
		fprintf(log, "OSS: Dirty bit of frame %d set, adding additional"
				" time to the clock\n", frmLoc);
		mode = "write has happened to";
	}
	fprintf(log, "OSS: Indicating to P%d that %s address %d\n", pcb, 
			mode.c_str(), mem);

}

#endif
