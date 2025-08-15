#ifndef INCREMENTER
#define INCREMENTER
#include <stdlib.h>
#include "PCB.h"
#include "page.h"
//probably could shorten. but being accurate to nanoseconds
#ifndef second
#define second 1000000000
#define HALFSECOND 500000000
#endif
//increments the clock by 250 milliseconds
int incrementClock(int *secs, PCB *pstbl, frame *frm, int time, FILE* log, double memAvg, double memTot){
	secs[1] += time;
	//if we need to output the tables, do so
	if(secs[1] >= second || 
	  (secs[1] >= HALFSECOND && (secs[1] - 10000) < HALFSECOND)){
		PCBOut(log, pstbl, frm);
		if(secs[1] >= second){
			secs[1] -= second;
			secs[0] += 1;
			double div = secs[0] + (secs[1] /second);
			memAvg = memTot / div;
		}
		return memAvg;
	}
	if(memTot != 0){
		double div = secs[0] + (secs[1] /second);
		memAvg = memTot / div;
	}
	return memAvg;
}
//check if enough time has passed, used for both event wait 
//and to check to see if a new user can be launched
int intervalCheck(int sec, int nano, int preSec, int preNano, int sIvl, int nIvl){
	if((sec - preSec >= sIvl) && (nano - preNano > nIvl)){return 1;}
	if(sec - preSec > sIvl + 1){return 1;}
	return 0;
}
#endif
