///////////////////////////////////////////////////////////////////////////////
//Programmer:		Gregory Shelton
//Class:		CS 4760
//Instructor:		Mark Hauschild
//Date Started:		11/20/2024
//Date Readme 1st cmplt:12/12/2024
//Notes:		6th project, resource management, deadlock resolution.
//Invocation:		./oss [hvn:s:t:i:]
//			./oss -n 7 -s 2 -i 10 -f logfile
//			would activate 7 workers, allowing 2 to run at a time,
//			with one being launched every 10 milliseconds
//			outputting oss's output to a file named "logfile"
//			(Note that all arguments must be numbers, 
//			h is optional for help manual 
//			-f is the only exception to this rule)
///////////////////////////////////////////////////////////////////////////////
Purpose is to fork several executables [user] off initial executable [oss].
This is to be done on a timer, synched between OSS, which increments the timer,
and the users, who communicate with oss via a message passing system. 
OSS uses these messages to simulate a page table and frame table which is 
simulated by treating the message passing as a set of memory requests, if a page is unavailable, it is "skipped" and treated as a page fault to be brought in after the time has passed. If, at wait check time, it is proven that no programs can resolve, oss will increment the clock until a user can resolve its memory request. The oss uses Least Recently Used policy to resolve memory requests.
		-h: Calls help manual
		-n: Sets number of processes to fork off
		-s: Sets number of processes to allow to run at a time
		-i: Interval in milliseconds between forking new worker 
		    processes
		-f: Name of log file 
		Defaults: -n:7, -s:5, -t:2, -f:logfile.txt.
///////////////////////////////////////////////////////////////////////////////
Actions taken:
		less happy with the amount of code in OSS,but not knowing which 		logs will stay, this is fine for now. PCBStruct.h is not 
		included in make as nothing needs to touch it. Still Have issues
		*stopping* output. It either immediately ceases logfile output 
		or ignores the protections I have. Wasn't much customizability 
		in this project, but went with keeping the page table in the PCB
		table.
