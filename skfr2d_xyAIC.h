#pragma once

/*
This is a standard search for a XY AIC 
mode can be loop or chain for a length nsteps
Using the cd_b324 list of bi-values 
the chain is a list of {biv_324 id + way }
The search starts with known start and end bi values 

*/
struct AICSP {
	BF384 freebiv;
	int ispot, mybiv, way;// i324 + way
	void Step();
}aicsp[30];
struct XYAIC {
	SOLV81  *p,*pr;
	int debug;
	int bend324, bendway,//must be used reverse way
		nlim, nlimmin,// max length searched 
		stop;// job done forces go back
	int tback[21], ntback;
	XYAIC();	
		void Close(AICSP* spend);
		void PrintBack(int el=0){
			int i324, way;
			for (int i = 0; i < ntback; i++) {
				SET_SPLIT_SET_WAY(tback[i], i324, way);
				s_b324[i324].OutAIC(way);
			}
			if (el)cout << endl;
		}
		int DoStep(int bst, int bnd, int nl, int nlm,int dbug=0) {
			stop = ntback = 0;
			nlim = nl; nlimmin=nlm;
			debug = dbug;
			AICSP & s= aicsp[0];
			s.mybiv = bst & ~BWAY;s.way= bst & BWAY;
			bend324=bnd & ~BWAY;bendway= bnd & BWAY;
			s.freebiv = pr->s_uns[2];//set to all biv
			s.ispot = 0;
			aicsp[1].Step();
			return ntback;
		}



}xyaicw;
XYAIC::XYAIC() {
	p = &solve.sv81w;// current status
	pr= &solve.svr;// status start of a step
	debug = 0;
}
void AICSP::Step() {
	int debug = xyaicw.debug;;
	if (xyaicw.stop)return;//finished
	*this = *(this - 1); ispot++;
	// apply last biv
	freebiv.Clear324(mybiv);
	S_B324& myb = s_b324[mybiv];
	CDNBV729& mynbv = (way) ? myb.nbv1 : myb.nbv2;// next to end
	if (debug) {
		myb.OutAIC(way);
		cout<<" in AIC " << ispot <<" "
			<< mynbv.dx+1<<cell_names[mynbv.cx]
			<< " attached " << mynbv.nts << endl;
	}
	// switch to new bivl using attached to mynbv
	//int nts = mynbv.nts;
	for (int ia = 0; ia < mynbv.nts; ia++) {
		SET_SPLIT_SET_WAY(mynbv.ts[ia], mybiv, way);// mode 324
		if (debug) { s_b324[mybiv].OutAIC(way); cout << endl; }
		if (freebiv.Off324(mybiv)) continue;//no way back
		if (debug) {cout << "ok" << endl;}
		if (mybiv != xyaicw.bend324) {
			if (ispot >= xyaicw.nlim) continue;;
			(this + 1)->Step();
			if (xyaicw.stop)return;//finished	
		}
		else {
			if (way == xyaicw.bendway) continue;// need reverse way
			xyaicw.Close(this);
			return;
		}
	}
}
void XYAIC::Close(AICSP* sf) {
	ntback = sf->ispot + 1;
	for (int i = 0; i < ntback; i++)
		tback[i] = aicsp[i].mybiv | aicsp[i].way;
	if (debug) {
		PrintBack();
		cout << " close ispot+1= " << ntback << endl;
	}
	if (sf->ispot <= nlimmin) stop = 1;
	else nlim = sf->ispot - 1;//  more search lower count
}

//=========== XY expand to contradiction
/*
 for long chains loops, better to first find length
*/
struct AICSPT {
	BF384 freebiv,stepbivs;
	DM9 allon, stepon;
	int ispot, mybiv, way;// i324 + way
	void StepLoop();
	void StepChain();
}aicspt[30];
