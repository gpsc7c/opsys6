#ifndef MSGBUF
#define MSGBUF
#define PERMS 0644
#include <sys/msg.h>
//structure for msgbuffer
typedef struct msgbuffer {
	long mtype;
	char strData[100];
	int termData;
	int rscData;
} msgbuffer;
#endif
