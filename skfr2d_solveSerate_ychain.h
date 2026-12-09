struct YSP {
	BF128 freecells;// next possible bi values to use 
	int ispot, mycell, cellway;
	void CyGo(int ec, int ew, BF128& f);	void CyStep(); 
	void DoStepCy();
}ysp[20];

struct ERYY {
	SOLV81  sv, * p;
	BF128 rclean1[9],// copy of all elims from slg
		elimsd,// known elims from global searh
		zeab,//first  elims for a search start digit 
		wdu, wbu,// in unit elims and biv
		df,//digit field unsolved
		dfb,// field of cells belonging to bi values
		dmu[27]; // field per unit
	int ubiv,// unit with a bi value (bit field)
		digit, unit, ca, cb, rating, // start
		dtarget, ctarget,ctway,chainmode,celim, 
		nlim, step, iret,stop,debug;
	void Cy_LoopSearch(int d, int ca, int waya, int cb, int wayb, int nsteps);
	void CyClose(YSP * sp);
}seryy;

// must have elims digit/ unit seen in cells bi values SLG engine


int SOLV81::R42() {// XY Wing AIC 3 cells 
	int iret = 0, celim;
	seryy.p = &solve.sv81w; 	
	seryy.sv = *seryy.p;
	memcpy(seryy.rclean1, slgybiv.rclean1, 9 * sizeof seryy.rclean1[0]);
	// rclean can have plenty of derived eliminations
	for (int id = 0; id < 9; id++) {
		BF128 wde = slgybiv.rclean1[id];
		if (wde.isEmpty()) continue;
		while( (celim = wde.getFirstCell()) >= 0){
			wde.Clear_c(celim);
			CDNBV729 cdw; cdw.GetC(id, celim);// see if >=2biv attached
			register int n = cdw.nts;	if (n < 2)continue;
			for (int i1 = 0; i1 < n - 1; i1++) {
				register int v1 = cdw.ts[i1], way = v1 & BWAY, d1;
				int elimdone = 0;
				v1 &= ~BWAY;//now index 324
				S_B324& biv1 = s_b324[v1];
				// use it direct so want end of biv in AIC mode
				if (way)d1 = biv1.d1; else d1 = biv1.d2;
				// get attached cells no naked pair/ triplet here
				CDNBV729 cdw1; cdw1.GetC(d1, biv1.c1);// cell biv
				if (!cdw1.nts)continue;
				BF128 seenc1;
				memcpy(seenc1.bf.u32, &cdw1.linksets.bf.u32[9], 12);
				seenc1.bf.u32[3] = 0;
				for (int i2 = i1 + 1; i2 < n; i2++) {
					register int v2 = cdw.ts[i2], way2 = v2 & BWAY, d2;
					v2 &= ~BWAY;//now index 324
					S_B324& biv2 = s_b324[v2];
					if (way2)d2 = biv2.d1; else d2 = biv2.d2;
					if (d1 == d2) continue;// must be 3 digits
					CDNBV729 cdw2; cdw2.GetC(d2, biv2.c1);
					// see if same cell is seen by both 
					BF128 seenc2;
					memcpy(seenc2.bf.u32, &cdw2.linksets.bf.u32[9], 12);
					seenc2.bf.u32[3] = 0; seenc2 &= seenc1;// now pivot if
					seenc2.Clear_c(celim); // not elim cell
					if (seenc2.isEmpty()) continue;
					iret = elimdone = 1;
					Clear(id, celim);
#ifdef SEROUT
					int c2 = seenc2.getFirstCell();
					cout << "XY Wing elim " << id + 1 << cell_names[celim];
					cout << "cells  " << cell_names[v1 - 243]
						<< " " << cell_names[c2]
						<< " " << cell_names[v2 - 243];
					cout << endl;
#endif
					break;
				}
				if (elimdone) break;
			}
		}
	}	
	if (iret)serate.SetRating(42);
	return iret;
}
//================================= y cycle search

int SOLV81::R6ycy(int rat) {
	if (rat < 66 || rat>70) return 0;// safety
	seryy.debug = 0;
	//if(rat==69)seryy.debug = 2;
	int debug = seryy.debug;
	if(debug)ImageCandidatsShort();
	int nst[5] = { 3,4,6,8,20 },	ns = nst[rat - 66];
	if (debug)cout << "R6ycy " << rat << " ns "<<ns << endl;
	seryy.rating = rat;	seryy.iret = seryy.chainmode = 0;
	memcpy(seryy.rclean1, slgybiv.rclean1, 9 * sizeof seryy.rclean1[0]);
	// rclean can have plenty of derived eliminations
	for (int id = 0; id < 9; id++) {
		BF128 wde = seryy.rclean1[id];
		if (wde.isEmpty()) continue;
		seryy.digit = id;
		if (debug) { cout << " for digit " << id + 1;		NameBf128List(" elims ", wde); }
		int celim, bitid =1 << id ;
		while ((celim = wde.getFirstCell()) >= 0) {
			wde.Clear_c(celim); 
			BF128 celimseen = (dm[id] & seryy.sv.ccm[1]) & cell_z3x[celim];
			int tbs[30], ntbs;  
			if (debug) {
				cout << cell_names[celim] << " nbiv seen " << ntbs;
				NameBf128List("   ", celimseen);
			}
			ntbs = celimseen.Table3X27(tbs);
			if (ntbs < 2) continue;

			// want a loop
			for (int i1 = 0; i1 < ntbs - 1; i1++) {
				int ca = tbs[i1], u1s = tcellsrcb[ca],va=cells[ca];
				int waya = ((va & ~ bitid) > bitid) ? 0:BWAY ;
				S_B324& sa = s_b324[ca + 243];
				int nend = (waya) ? sa.nbv1.nts : sa.nbv2.nts;
				if (!nend)  continue;		
				for (int i2 = i1+1; i2 < ntbs ; i2++) {
					int cb = tbs[i2], u2s = tcellsrcb[cb],u12s=u1s&u2s;
					if (!u12s) continue; // no common unit
					int vb = cells[cb],wayb = ((vb & ~bitid) > bitid) ? BWAY :0;
					S_B324& sb = s_b324[cb + 243];
					int nendb = (wayb) ? sb.nbv1.nts : sb.nbv2.nts;
					if (!nendb)  continue; 
					if (debug)cout<<id+1 << cell_names[celim]
						<< " --->> ca " << cell_names[ca]<<" " << cell_names[cb] << endl;
					seryy.zeab= (dm[id] & cell_z3x[ca]) & cell_z3x[cb];
					seryy.Cy_LoopSearch(id, ca,waya, cb, wayb,ns);
					// stop at first
					if (seryy.iret) {
						if (debug)cout << "seen ycycle ok" << endl;
						serate.SetRating(rat);	return 1;	}
				}
			}
		}
	}
	return 0;
}
void ERYY::Cy_LoopSearch(int d,int eca,int ewaya, int ecb,int ewayb, int nsteps) {
	ca = eca; cb = ecb; digit = d; 
	int debug = seryy.debug;
	nlim = nsteps; stop =  0;
	dtarget = digit; ctarget = ecb; ctway =ewayb;
	BF128 free = solve.sets.c2345[0];
	if (debug) {
		cout << " Cy_search " << " d " << digit + 1 << cell_names[ca] 
			<< " target "	<< cell_names[cb]  << " lim " << nlim  << endl;
	}
	ysp[0].CyGo(eca, ewaya, free);// ca on cb off
}
void YSP::CyGo(int ec, int ew, BF128& f) {
	ispot = 0; mycell = ec; cellway = ew; freecells = f;
	ysp[1].CyStep();
}
void YSP::CyStep() {
	int debug = (seryy.debug > 1)? 1:0;
	if (seryy.stop)return;//finished	
	*this = *(this - 1); ispot++;
	freecells.Clear_c(mycell);// clear previous cell
	S_B324& myb = s_b324[mycell + 243];
	CDNBV729 * mynbv = myb.WayGetEnd(cellway);// attached next
	int dx = myb.WayGetEndD(cellway);// digit for next
	//CDNBV729& mynbv = (cellway) ? myb.nbv1 : myb.nbv2;
	if (debug) 	cout << ispot << " in cell " << cellway << " " << cell_names[mycell] 
		<<" attached "<< mynbv->nts << endl;
	BF128 seen = (solve.sv81w.dm[dx] & cell_z3x[mycell])& solve.sets.c2345[0];

	// switch to new cell using attached to mynbv
	for (int ia = 0; ia < mynbv->nts; ia++) {
		SET_SPLIT_SET_WAY(mynbv->ts[ia], mycell, cellway);// mode 324
		mycell -= 243; // mode 81 now
		if (debug) 	cout << " new cell " << cellway << " " << cell_names[mycell] << endl;
		if (seen.Off_c(mycell)) continue;
		//if (ispot == 1 && mycell == seryy.ctarget)	continue;
		if (freecells.Off_c(mycell)) continue;
		if (mycell==seryy.ctarget) {// hit target  
			if (debug) 	cout << " seen target "<< cellway<<" "<< seryy.ctway << endl;
			if (cellway != seryy.ctway) return;
			seryy.CyClose(this);
			return;
		}
		if (ispot >= seryy.nlim) return;
		(this + 1)->CyStep();
		if (seryy.stop)return;//finished	
	}
}
void ERYY::CyClose(YSP* sf) {
	int debug = seryy.debug;
	if (debug) cout << "close ispot= " << sf->ispot << endl;
	if (chainmode) {
		stop = iret=1;
		solve.sv81w.Clear(digit, celim);
		if (debug)cout << "cyclose chain mode clear " 
			<< digit + 1 << cell_names[celim] << endl;
#ifdef SEROUT
		sf->mycell = cb;// last cell needed here
		cout << "seen active  y chain ispot= " << sf->ispot << " ";
		for (int i = 0; i <= sf->ispot; i++) cout << cell_names[ysp[i].mycell] << " ";
		cout << endl;
#endif		
		if (debug)solve.sv81w.ImageCandidatsShort();
		return;
	}

	iret = stop=1;// stop at first
	sf->mycell = cb;// last cell needed here
	YSP* s = ysp;
	solve.sv81w.Clean(seryy.digit,seryy.zeab);
	if (debug) {
		cout << "clean elim digit " << seryy.digit + 1;	NameBf128List(" cells ", seryy.zeab);
	}
	while (s < sf) {
		int way = s->cellway, c1 = (s++)->mycell,  c2 = s->mycell;
		S_B324 & sb = s_b324[c1 + 243];
		int d = sb.WayGetEndD(way);
		//cout <<"elim "<<d+1<<  cell_names[c1] << " " << cell_names[c2] << endl;
		BF128 e = (rclean1[d] & cell_z3x[c1]) & cell_z3x[c2];
		if (e.isNotEmpty()) {
			solve.sv81w.Clean(d, e);
			if (debug) {
				cout << "clean digit " << d + 1;	NameBf128List(" cells ", e);
			}
		}
	}
#ifdef SEROUT
	if (iret) {
		cout << "seen active  y loop ispot= " << sf->ispot << " ";
		for (int i = 0; i <= sf->ispot; i++) cout << cell_names[ysp[i].mycell] << " ";
		cout << endl;
	}
#endif
}

//==========================  y chain search
int SOLV81::R6ych(int rat) {
	if (rat < 67 || rat>70) return 0;// safety
	seryy.debug = 0;
	//if (rat == 69)seryy.debug = 2;	
	int debug = seryy.debug;
	if (debug)ImageCandidatsShort();
	int nst[5] = { 3,4,6,8,20 }, ns = nst[rat - 67];
	if (debug)cout << "R6ych " << rat << " ns " << ns << endl;
	seryy.rating = rat; seryy.iret = 0; seryy.chainmode = 1;
	memcpy(seryy.rclean1, slgybiv.rclean1, 9 * sizeof seryy.rclean1[0]);
	// rclean can have plenty of derived eliminations
	for (int id = 0; id < 9; id++) {
		BF128 wde = seryy.rclean1[id];
		if (wde.isEmpty()) continue;
		seryy.digit = id;
		if (debug) { cout << " for digit " << id + 1;		NameBf128List(" elims ", wde); }
		int celim, bitid = 1 << id;
		while ((celim = wde.getFirstCell()) >= 0) {
			wde.Clear_c(celim);
			BF128 celimseen = (dm[id] & seryy.sv.ccm[1]) & cell_z3x[celim];
			int tbs[30], ntbs; 
			seryy.stop = 0;
			if (debug) {
				cout << cell_names[celim] << " nbiv seen " << ntbs;
				NameBf128List("   ", celimseen);	}
			ntbs = celimseen.Table3X27(tbs);
			if (ntbs < 2) continue;

			seryy.celim = celim;// want a chain
			for (int i1 = 0; i1 < ntbs - 1; i1++) {
				int ca = tbs[i1], u1s = tcellsrcb[ca], va = cells[ca];
				int waya = ((va & ~bitid) > bitid) ? 0 : BWAY;
				S_B324& sa = s_b324[ca + 243];
				int nend = (waya) ? sa.nbv1.nts : sa.nbv2.nts;
				if (!nend)  continue;
				for (int i2 = i1 + 1; i2 < ntbs; i2++) {
					int cb = tbs[i2], u2s = tcellsrcb[cb], u12s = u1s & u2s;
					if (u12s) continue; // not a loop, no common unit here 
					int vb = cells[cb], wayb = ((vb & ~bitid) > bitid) ? BWAY : 0;
					S_B324& sb = s_b324[cb + 243];
					int nendb = (wayb) ? sb.nbv1.nts : sb.nbv2.nts;
					if (!nendb)  continue;
					if (debug)cout << id + 1 << cell_names[celim]
						<< " --->> ca " << cell_names[ca] << " " << cell_names[cb] << endl;
					seryy.zeab = (dm[id] & cell_z3x[ca]) & cell_z3x[cb];
					seryy.Cy_LoopSearch(id, ca, waya, cb, wayb, ns);
					if (seryy.stop) break;
				}
				if (seryy.stop) break;
			}
			// stop if a new assign is there
			if (solve.sv81w.s_uns[1].isNotEmpty()) break;
		}
		if (solve.sv81w.s_uns[1].isNotEmpty()) break;
	}
	if (seryy.iret) {
		if (debug)cout << "seen ycchain  ok" << endl;
		serate.SetRating(rat);	return 1;
	}
	return 0;

}
