#ifndef FRAMES
#define FRAMES
#define PAGE 1000
#define USERMEM 32
#define OSSMEM 128
typedef struct frame{		//typedef for a frame
	int occ;		//if it's occupied
	int LRUSec;		//when was the last time it ran (seconds)
	int LRUNan;		//when was the last time it ran (nanoseconds)
	int dirty;		//was it written to since logged in the table
	int ID;			//what page ID do we contain
	int locID;		//what is our number in the frame table
} frame;
typedef struct page{		//typedef for a page
	int ID;			//what is our ID
	int LASec;		//when were we last accessed second count
	int LANan;		//when were we last accessed nanosecond cound	
	int frmIn;		//what frame are we in
} page;
//what memory value did we access
int trueMemVal(int frm, FILE* logfile){
	return frm * PAGE + rand()%PAGE;
}
//set when we were last accessed
void setFrmSec(frame *frm, int sec, int nan){
	frm->LRUSec = sec;
	frm->LRUNan = nan;
}
//update the page held in the frame
page upd8Pg(frame frm, page pg){
	pg.LASec = frm.LRUSec;
	pg.LANan = frm.LRUNan;
	pg.frmIn = frm.locID;
	return pg;
}
//load a page into the table
page loadPg(frame *frm, page pg, int *time){
	frm->occ = 1;
	frm->dirty = 0;
	frm->ID = pg.ID;
	frm->LRUSec = time[0];
	frm->LRUNan = time[1];
	return(upd8Pg(*frm, pg));
}
//remove a page from the table
void unloadPg(frame *frm){
	frm->occ = frm->dirty = frm->LRUSec = frm->LRUNan = 0;
	frm->ID = -1;
}
/* old method for finding page in the table, here for posterity
bool frmChange(frame *frm, page *pg, int *time){	
	int i;
	for(i = 0; i<OSSMEM && frm[i].ID != pg->ID;i++){}
	if(frm[i].ID != pg->ID){return false;}
	*pg = loadPg(&frm[i], *pg, time);
	return true;
}*/
//removes a frame from the table by ID
void frmClear(frame *frm, page *pg){	
	int i;
	for(i = 0; i<OSSMEM && frm[i].ID != pg->ID;i++){}
	if(frm[i].ID == pg->ID){
		unloadPg(&frm[i]);
		pg->frmIn = -1;
	}
}
//swaps occupy value for a frame
void frmOccupy(frame *frm){
	frm->occ = 1 - frm->occ;
}
//swaps dirty bit value for a frame
void frmSetDirt(frame *frm){
	frm->dirty = 1 - frm->dirty;
}
//creates a page from a PCB table code
void createPg(page *pg, int n, int i, int s, int na){
	pg->ID = (n * USERMEM * PAGE) + (i * PAGE);
	pg->LASec = s;
	pg->LANan = na;
	pg->frmIn = -1;
}
//deletes a page's values
void delPg(page *pg){
	pg->ID = pg->LASec = pg->LANan = 0;
}
//sets all frames to basic entry until n
void setFrames(frame *frm, int n){
	for(int i = 0; i < n; i++){
		frm[i].locID = i;
		unloadPg(&frm[i]);
	}
}
//randomly selects read or write
bool chooseDirt(frame* frm, int loc){
	int readWrite = rand()%6;
	if(readWrite == 5){
		if(loc != -1 && frm[loc].dirty == 0){
			frmSetDirt(frm);
		}
		return true;
	}
	return false;
}
//checks frame Table for a page, sets location if found
bool chkFrames(frame* frm, page pg, int* loc){
	for(int i = 0; i < OSSMEM; ++i){
		if(frm[i].ID == pg.ID){
			*loc = i;
			return true;
		}
	}
	return false;
}
//Judges Least Recently Used page (prefers an empty page if one exists) to
//swap out page for in table
page findPage(frame *frm, page pg, int *time, int* dirt, int* loc){
	int lowS = 100;
	int lowN = -1;
	int low = 0;
	for(int i = 0; i < OSSMEM; i++){
		//exit if an empty page found
		if(frm[i].ID == -1){
			low = i;
			break;
		}
		//track LRU
		if(frm[i].LRUSec < lowS){
			lowS = frm[i].LRUSec;
			lowN = frm[i].LRUNan;
			low = i;
		}
		else if(frm[i].LRUSec == lowS && frm[i].LRUNan < lowN){
			lowN = frm[i].LRUNan;
			low = i;
		}
	}
	//locks information in and sends it back
	chooseDirt(frm, low);
	*dirt = frm[low].dirty;
	*loc = low;
	return(loadPg(&frm[low], pg, time));
}
#endif
