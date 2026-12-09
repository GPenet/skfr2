/*

enum SolvingTechnique {
	LastCell = 10,				///< last cell in row column box
	SingleBox = 12,               ///< single in box
	Single_R_C = 15,              ///< single in row or column
	Single_after_Locked = 17,		///< locked in box  clearing row/col ?? giving a fix??
	PointingClaiming = 19,        ///< unknown
	HiddenPair_single = 20,		///< hidden pair, hidden fix 
	NakedSingle = 23,				///< cell one candidate 
	HiddenTriplet_single = 25,    ///< Hidden triplet, fix
	Locked_box = 26,				///< locked in box, no fix
	Locked_RC = 28,				///< locked in row/col  no fix
	NakedPair = 30,               ///< 2 cells containing 2 digits
	XWing = 32,                   ///< XWing
	HiddenPair = 34,              ///< 2 digits locked in 2 cell
	Naked_triplet = 36,           ///< 3 cells containing 3 digits   
	swordfish = 38,               ///< swordfish   
	HiddenTriplet = 40,           ///< 3 digits in 3 cells
	XYWing = 42,					///< XYWing
	XYZWing = 44,					///< XYZWing
	UniqueRect1 = 45,             ///< UR type(s)  basic, on digit active, twins
	UniqueRect2 = 46,             ///< UR hidden locked setlocked set
	UniqueRect3 = 47,             ///< UR naked locked set
	UniqueLoop1 = 48,             ///< UL  locked set also URnaked quad
	UniqueLoop2 = 49,             ///< UL naked locked set
	NakedQuad = 50,				///< 4 cells with 4 digits
	UniqueLoop3 = 51,             ///< UL highest rating
	Jellyfish = 52,				///< jellyfish
	HiddenQuad = 54,				///< 4 digits in 4 cells
	BUG = 56,                     ///< in fact 5.6 to 6.1
	AlignedPairExclusion = 62,
	AIC_X_cycle = 65,
	Forcing_ChainX = 66,          ///<  at least 6.6 6.7 f(length)
	AIC_XY = 70,
	AlignedTripletExclusion = 75,
	NishioForcingChain = 75,
	MultipleForcingChain = 80,
	DynamicForcingChain = 85,
	DynamicForcingChainPlus = 90,
	NestedForcingChain = 95,
	NestedLevel3 = 100,
	NestedLevel4 = 105,
	NesttedLevel5 = 110

};

void PUZZLE::SetEr() {  // something found at the last difficulty level
	if((cycle==1)&& difficulty>edmax) edmax=difficulty;
	if(((!assigned)|| (!epmax))&& difficulty>epmax) epmax=difficulty;
	if(difficulty>ermax) ermax=difficulty;
}
*/


/*	Upper bound for chains is actually unbounded: 
the longer chain, the higher rating.
 */
USHORT  steps[] = { 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128,
			192, 256, 384, 512, 768, 1024, 1536, 2048, 3072, 
	4096, 6144, 8192 };

int GetDifficultyIndex(int v) {
	if (v <= 4) return 0;
	if (v > 8192) return 23;
	for (int i = 1; i < 23; i++)if (v <= steps[i]) return i;
	return 23;
}

struct TWASS {// temp storage cells to assign
	int t[20][2], nt;
	void Add(int c, int d) {
		if (nt > 19) return;
		for (int i = 0; i < nt; i++) if (c == t[i][0]) return; // no redundancy
		t[nt][0] = c; t[nt++][1] = d;
	}
	void AddMess(int c, int d) {
		cout << "asked ass c " << c + 1 << " d " << d + 1 << endl;
		Add(c, d);
	}	
	void DoAss();
}twass;
void TWASS:: DoAss() {
	for (int i = 0; i < nt; i++)
		solve.sv81w.Assign(t[i][1], t[i][0]);
}
struct URUL {
	int c3, c4, digs, ncells,rating;
	inline void Add(int ec3, int ec4, int d, int n=4, int r = 0) {
		c3 = ec3; c4 = ec4; digs = d; ncells = n; rating = r;
	}


}turul[20];

struct SERATE {
	BF128 cbiv;
	int er, ep, ed, miner, minep, mined, maxer, maxep, maxed,assigned;
	int stop,activeunits,activedigits,
		isybiv,isbsactive,isallbiv,nturul;
	void Initp() { er = ep = ed = 0; }// needed for debugging
	void Init(SOLVE * s) {	er = ep = ed =assigned=stop= 0;	
	}
	void SetRating(int x) {
#ifdef SEROUT
		if (x >= SEROUT) {
			cout << "tt-> active Er " << x << endl;
			if (x <= SEROUTEND) solve.sv81w.ImageCandidatsShort();
		}
#endif
		if (!ed)ep =ed = x;
		if (x <= 23)assigned++;
		if ((!assigned) && ep<x  ) ep = x;
		if (x > er) er = x;

	}
}serate;

#include "skfr2d_solveSerate_url.h"
#include "skfr2d_solveSerate_bugs.h" 
#include "skfr2d_solveSerate_exclusion.h" 
#include "skfr2d_solveSerate_xchain.h" 
#include "skfr2d_solveSerate_ychain.h" 
#include "skfr2d_xybiv.h"
//#include "sku02_xybiv_multi.h"
//#include "sku02_z85_dynamic.h"

void SOLVE::SolveSerateSukaku() {
	memcpy(g0, pzhe->gsol, sizeof g0);
	sv81w.InitSukaku();
	SolveSerateGo("sukaku");
}

void SOLVE::SolveSerate(char* ze) {
	serate.Initp();// needed to control debugging
	solve.opp = 0;
	//cout << "solve serate" << endl;
	if (Init(ze))return;
	//cout << "solve serate go" << endl;
	SolveSerateGo(ze);
}

void SOLVE::SolveSerateGo(const char* ze) {
	ur_ul.Init_urul();
#ifdef SEROUT
	for (int i = 0; i < 81; i++) cout << pzhe->gsol[i] + 1;
	cout << " sol returned" << endl;
	if (SEROUT == 10)sv81w.ImageCandidatsShort();
#endif
	step = 0;
	serate.Init(this);
	sv81w.R10LastInUnit();
	while (++step <80 && sv81w.unsolved_cells.isNotEmpty()) {
#ifdef SEROUT
		cout << ">>>>>>>>>>>>>>>>>>>>>>>>step " << step << endl;
		//if (step  > 9) break;
		if (0) {
			cout << " test set live update" << endl;
			for (int i = 0; i < 12; i++) {// 27 sets
				int all = 0;
				cout << " status i=" << i + 1 << endl;
				for (int j = 0; j < 10; j++) {//  ass or number of cells or digits
					int v = sv81w.s_uns[j].bf.u32[i];
					if (v)cout << Char27out(v) << " " << j << endl;
					all |= v;
				}
				cout << Char27out(all) << " all" << endl;
			}

			for (int i = 0; i < 10; i++) {
				cout << i << "status s_uns" << endl;
				sv81w.s_uns[i].Status();
			}
		}

#endif
		if (serate.stop || sv81w.bug) break;
		sv81w.Idiag();
		svr = sv81w;
		{
			
			if (sv81w.R12LastInBox()) continue;
			if (sv81w.R15LastInRC()) continue;
			if (sv81w.R17()) continue;
			sv81w.BuildBiv();
			sv81w.Build_sunscum();
			if (sv81w.R20()) continue;
			if (sv81w.R23()) continue;
			if (sv81w.R25()) continue;
			if (sv81w.R26()) continue;
			if (sv81w.R28()) continue;
		}
		// get active units
		{
			//cout << "call setsbuild" << endl;			//SetsBuild();
			serate.activeunits = SolveU1(1);
#ifdef SEROUT
			if (SEROUT == 30)cout << Char27out(serate.activeunits) << " active units" << endl;
#endif			
		}
		if (serate.activeunits)if (sv81w.R30()) continue;//NP

		// get active digits
		{
			serate.activedigits = SolveF1(1, 1);// rc
			if (0) {
				cout << Char9out(serate.activedigits) << " active digits" << endl;
				for (int i = 0; i < 9; i++)
					if (serate.activedigits & (1 << i)) {
						ser65.elims = solve.rclean1[i];
						NameBf128List("Elims list:", ser65.elims);
						sv81w.ImageOne(i);
					}
			}
			
#ifdef SEROUT
			if (SEROUT == 30)cout << Char9out(serate.activedigits) << " active digits" << endl;
#endif			

		}
		{
			//sv81w.ImageCandidatsShort();
			if (serate.activedigits)if (sv81w.R32()) continue;//XW
			if (serate.activeunits)if (sv81w.R34()) continue;//HP
			if (serate.activeunits)	if (sv81w.R36()) continue;//NP3
			if (serate.activedigits)if (sv81w.R38()) continue;//XW3
			if (serate.activeunits)if (sv81w.R40()) continue;//HP3

		}
#ifdef SEROUT
		if(SEROUT==42)		sv81w.ImageCandidatsShort();
#endif		
		// 42 44   
		{
			serate.isybiv = IsYbiv(1);
#ifdef SEROUT
		if (SEROUT == 42)	cout << serate.isybiv << " active ybiv" << endl;
#endif	
			if (serate.isybiv)if(sv81w.R42()) continue;
			if (sv81w.R44()) continue;
		}
		//UR UL + 52 54
		{
			ur_ul.Build_uruld();
			if (ur_ul.DoEr45()) continue;
			if (ur_ul.DoEr46()) continue;
			//sv81w.ImageCandidatsShort();
			if (ur_ul.DoEr47()) continue;
			if (ur_ul.DoEr48()) continue;
			if (ur_ul.DoEr49()) continue;
			if (serate.activeunits && sv81w.R50()) continue;
			if (ur_ul.DoEr50()) continue;
			if (ur_ul.DoEr51()) continue;
			if (serate.activedigits && sv81w.R52()) continue;
			if (ur_ul.DoEr52()) continue;
			if (ur_ul.DoEr53()) continue;
			if (serate.activeunits && sv81w.R54()) continue;
		}
		if (sv81w.DoEr56()) continue;// BUGS
		serate.isbsactive = ser62.IsBandStack();
#ifdef SEROUT
		if (serate.isbsactive) {
			cout << "active bands stacks" << endl;
			for (int ibs = 0; ibs < 6; ibs++) {
				DM9 w9 = ser62.active_elims_bs[ibs];
				if (w9.IsEmpty()) continue;
				cout << "band stack " << ibs + 1 << " active" << endl;
				for (int i = 0; i < 9; i++)if (w9.Getd(i).isNotEmpty()) {
					cout << i + 1 << " ";
					BF128 w = w9.Getd(i);
					NameBf128List(" e: ", w);
				}
			}

		}
#endif


		if (serate.isbsactive&&sv81w.DoEr62()) continue;//aligned pairs
#ifdef SEROUT
		cout << "65<<" << endl;
		if (SEROUT <= 65)sv81w.ImageCandidatsShort();
#endif
		//entries 65/70  X Y chains/loops 
		{
			if (serate.activedigits && sv81w.DoEr6x(65)) continue;
			if (serate.activedigits && sv81w.DoEr6x(66)) continue;
			//sv81w.ImageCandidatsShort();
			sv81w.BuildBiv_Cdnbv_c();
			if (serate.isybiv && sv81w.R6ycy(66)) continue;
			if (serate.activedigits && sv81w.DoEr6x(67)) continue;
			if (serate.isybiv && sv81w.R6ych(67)) continue;
			if (serate.isybiv && sv81w.R6ycy(67)) continue;
#ifdef SEROUT
			cout << "68<<" << endl;			
			if (SEROUT ==68)sv81w.ImageCandidatsShort();
#endif
			if (serate.activedigits && sv81w.DoEr6x(68)) continue;
			if (serate.isybiv && sv81w.R6ych(68)) continue;
			if (serate.isybiv && sv81w.R6ycy(68)) continue;
#ifdef SEROUT
			cout << "69<<" << endl;
#endif
			if (serate.activedigits && sv81w.DoEr6x(69)) continue;
			if (serate.isybiv && sv81w.R6ych(69)) continue;
			if (serate.isybiv && sv81w.R6ycy(69)) continue;
#ifdef SEROUT
			cout << "70y<<" << endl;
#endif
			if (serate.isybiv && sv81w.R6ych(70)) continue;
			if (serate.isybiv && sv81w.R6ycy(70)) continue;
		}
#ifdef SEROUT
		cout << "70xy<<" << endl;
		if (SEROUT == 70)sv81w.ImageCandidatsShort();
#endif
		//sv81w.ImageCandidatsShort();
		serate.isallbiv = IsAllBiv(1);
		sv81w.BuildBiv_Cdnbv();
		sv81w.BuildCdElim729();
		// entries XY bi values 
		if (serate.isallbiv && sv81w.R70()) continue;
		//cout << "75Tr<<" << endl;
		if (serate.isbsactive&&ser62.Go75()) continue;// triplet
		break;
		// entry triplet Nishio
		{
			if (serate.activedigits && sv81w.DoEr75X()) continue;
		}
		if (serate.activedigits) {
			cout<<Char9out(serate.activedigits) << "still active digit after Nishio stop to see" << endl;
			serate.stop = 1;
			sv81w.ImageCandidatsShort();
			for (int i = 0; i < 9; i++)
				if (serate.activedigits & (1 << i))sv81w.ImageOne(i);
			break;//	return;
		}
		break;

		//if (sv81w.DoEr80()) continue;// multi
		break;
		//if (sv81w.DoER85()) continue;// dynamic

		break; // not solved 
	}
	if (sv81w.unsolved_cells.isEmpty()) {
		skfr2ii.Er = serate.er;
		skfr2ii.EP = serate.ep;
		skfr2ii.ED = serate.ed;
	}

}
int SOLV81::GetUnitFloors(int iu, int n) {
	BF128 w = unsolved_cells & units3xBM[iu];
	int f = 0;
	for (int id = 0; id < 9; id++) {// 9 digits
		int nn = (w & dm[id]).Count96();
		if (nn && nn <= n) f |= 1 << id;
	}
	return f;
}
inline int SOLV81::GetFloors(BF384& s, int u) {
	register int f = 0,bu=1<<u;
	for (int id = 0; id < 9; id++)
		if(s.bf.u32[id]&bu)f |= 1 << id;
	return f;
}
void SOLV81::R10LastInUnit() {
	int loop = 1;
	BF128FROM384(wc1, 1, s_uns);//cells one digit
	if (wc1.isEmpty()) return;// must be a single cell
	while (loop) {
		loop = 0;
		for (int u = 0; u < 27; u++) {
			BF128 a = unsolved_cells & units3xBM[u];
			if (a.isEmpty()) continue;
			BF128 b = a & wc1;// max one cell
			if (a == b) {// this is a last in unit
				int c = a.getFirstCell(),d;
				bitscanforward(d, cells[c]);// get the dig
				Assign(d, c);
				serate.SetRating(10);
				loop = 1;
			}
		}
	}
}
int SOLV81::BuildSetSeqLast(int mode) {
	BF384 x; x.SetAll_0();
	int ir = 0;
	switch (mode) {
	case 12: {// last in box
		for (int i = 0; i < 9; i++) {
			int v = s_uns[1].bf.u32[i]&0777000000;// box sets
			if (v) {
				ir++; x.bf.u32[i] = v;
			}
		}
		if (!ir) return 1;
		sseqw.Init(x);// last in expected 
		return 0;
	}
	case 15: {// last in RC
		for (int i = 0; i < 9; i++) {
			int v = s_uns[1].bf.u32[i] & 0777777;// RC sets
			if (v) {
				ir++; x.bf.u32[i] = v;
			}
		}
		if (!ir) return 1;
		sseqw.Init(x);// last in expected 
		return 0;
	}
	}
	return 1;
}
int SOLV81::R12LastInBox() {
	//cout << "entry 12" << endl;
	//s_uns[1].Status();
	if (BuildSetSeqLast(12)) return 0;
	//cout << "entry 12 go" << endl;
	//sseqw.x.Status();
	int dig, u;
	while ((u = sseqw.Get(dig)) >= 0) {
		BF128 w = dm[dig] & units3xBM[u];
		int cell = w.getFirstCell();
		//cout << dig + 1 << cell_names[cell] << " ass 12" << endl;
		Assign(dig, cell);
	}
	serate.SetRating(12); return 1;
}
int SOLV81::R15LastInRC() {
	//cout << "entry 15" << endl;
	//s_uns[1].Status();
	if (BuildSetSeqLast(15)) return 0;
	//cout << "entry 15 go" << endl;
	//sseqw.x.Status();
	int dig, u;
	while ((u = sseqw.Get(dig)) >= 0) {
		BF128 w = dm[dig] & units3xBM[u];
		int cell = w.getFirstCell();
		//cout << dig + 1 << cell_names[cell] << " ass 15" << endl;
		Assign(dig, cell);
	}
	serate.SetRating(15); return 1;
}
inline void SOLV81::Build_sunscum() {
	s_uns23 = s_uns[2] | s_uns[3];
	s_uns24 = s_uns23 | s_uns[4];
	s_unsall = s_all - s_uns[0];
	s_uns5m = s_unsall | s_uns24;
	BF128* csets = solve.sets.c2345,*ccum=solve.sets.ccum34;
	memset(csets, 0, sizeof solve.sets.c2345);
	memcpy(&csets[0], &s_uns[2].bf.u32[9], 12);
	memcpy(&csets[1], &s_uns[3].bf.u32[9], 12);
	memcpy(&csets[2], &s_uns[4].bf.u32[9], 12);
	memcpy(&csets[3], &s_uns5m.bf.u32[9], 12);
	memset(ccum, 0, sizeof solve.sets.ccum34);
	memcpy(&ccum[0], &s_uns23.bf.u32[9], 12);
	memcpy(&ccum[1], &s_uns24.bf.u32[9], 12);
}
// derived from the brute force
int SOLV81::R17() { // locked in box  clearing row/col -> giving a fix
	twass.nt = 0;
	int b2[3] = { 1,0,0 }, b3[3] = { 2,2,1 };
	BF128 unsdiag;
	unsdiag.Diag3x27(unsolved_cells);
	for (int id = 0; id < 9; id++) {// 9 digits
		//cout << "17 digit " << id + 1 << endl;
		BF128 w = dm[id], wdiag;
		int cell;
		if (w.Count96() <= 12) continue;
		for (int ib = 0; ib < 3; ib++) {// 3 bands
			register uint32_t A = w.bf.u32[ib], Ar = A,
				Shrink = (TSM[A & X9] | TSM[(A >> 9) & X9] << 3
					| TSM[(A >> 18)] << 6);
			A &= TCM[Shrink];// if 0 bug not expected here
			if (Ar == A) continue;// nothing expected here
			A &= unsolved_cells.bf.u32[ib];
			// check  assigned rows boxes
			for (int iw = 0; iw < 6; iw++) {
				register uint32_t R = A & t6RB[iw];
				if (_popcnt32(R) == 1) {
					bitscanforward(cell, R);
					twass.Add(cell + 27 * ib, id);
				}
			}
		}
		wdiag.Diag3x27(w);		// same on column after tranpose
		for (int ib = 0; ib < 3; ib++) {// 3 bands
			register uint32_t A = wdiag.bf.u32[ib], Ar = A,
				Shrink = (TSM[A & X9] | TSM[(A >> 9) & X9] << 3
					| TSM[(A >> 18)] << 6);
			A &= TCM[Shrink];// if 0 bug not expected here
			if (Ar == A) continue;// nothing expected here
			A &= unsdiag.bf.u32[ib];
			// check  assigned rows boxes
			for (int iw = 0; iw < 6; iw++) {
				register uint32_t R = A & t6RB[iw];
				if (_popcnt32(R) == 1) {
					bitscanforward(cell, R);
					twass.Add(cdiag[cell + 27 * ib], id);
				}
			}
		}
	}
	if (twass.nt) {
		serate.SetRating(17);
		twass.DoAss();		return twass.nt;
	}
	else return 0;
}

//=========== bi values handling
void SOLV81::BuildBiv() {// setup biv table s_b324 dbf,d1,d2 c1,d2
	memcpy(sr_uns, s_uns, sizeof(sr_uns));
	ntsbiv = ntscbiv = ntsdbiv = 0;
	sseqw.Init(s_uns[2]);// all bi values 
	int r,i12;
	while ((r = sseqw.Get(i12)) >= 0) {
		int i324 = 27 * i12 + r;//index for s_b324
		S_B324& s = s_b324[i324];
		if (i12 < 9) {// this is a digit set 
			BF128 w = dm[i12] & units3xBM[r];
			if (s.Set(w, i12, r)) {
				tsbiv[ntsbiv++] = i324;
				tsdbiv[ntsdbiv++] = i324;
			}
		}
		else {// cell bi value
			int c = 27 * (i12 - 9) + r, v = cells[c];
			s.SetCell(c, v);
			tsbiv[ntsbiv++] = i324;
			tscbiv[ntscbiv++] = i324;
		}
	}
	//cout << "seen non redundant biv " << ntsbiv << endl;
}
void SOLV81::BuildBiv_Cdnbv_c() {
	//cout << "BuildBiv_Cdnbv_c()" << endl;
	for (int ib = 0; ib < ntscbiv; ib++) {
		int c324 = tscbiv[ib], c = c324 - 243;
		S_B324& sb = s_b324[c324];
		//sb.Out();
		sb.LinkNBV_c();//set links to cdnbv of the set
		//cout << c324 <<" " << cell_names[c]  << " biv links "
		//	<< sb.nbv1.nts << " " << sb.nbv2.nts << endl;
	}

}
void SOLV81::BuildBiv_Cdnbv() {
	edebuggetn = 0;
	//_active.Init();// no candidate link to biv done
	for (int ib = 0; ib < ntsbiv; ib++) {
		S_B324& sb = s_b324[tsbiv[ib]];
		//cout << " see ";sb.Out();
		sb.LinkNBV();//set links to cdnbv of the set
	}
}
void SOLV81::BuildCdElim729() {
	cdactive_elims.Init();
	ncdtelim = 0;
	int  celim;
	memcpy(seryy.rclean1, slgxybiv.rclean1, 9 * sizeof seryy.rclean1[0]);
	// rclean can have plenty of derived eliminations
	for (int id = 0; id < 9; id++) {
		BF128 wde = slgxybiv.rclean1[id];
		if (wde.isEmpty()) continue;
		while ((celim = wde.getFirstCell()) >= 0) {
			wde.Clear_c(celim);
			int i729 = 9 * celim + id;
			cdnbv729[i729].GetN(id, celim);// biv attached
			if (cdnbv729[i729].nts > 1) {
				cdtelim[ncdtelim++] = i729;
				cdactive_elims.Set(id, celim);
			}
		}
	}
	if (0) {
		cout << ncdtelim << " possible elims thru biv BuildCdElim729() " << endl;
		for (int i = 0; i < ncdtelim; i++) {
			int i729 = cdtelim[i], c = i729 / 9, d = i729 - 9 * c;
			cout << d + 1 << cell_names[c] << " ";
		}
		cout << endl;
	}

}




//============= difficulty process 
int SOLV81::R20() {// hidden pair, hidden fix
	twass.nt = 0;
	for (int ifl = 0; ifl < 36; ifl++) {
		int fl = floors_2d[ifl], d1, d2;
		bitscanforward(d1, fl);	bitscanreverse(d2, fl);
		int ucom = s_uns[2].bf.u32[d1] & s_uns[2].bf.u32[d2];
		if (!ucom) continue;
		int u;
		while (ucom) {
			bitscanforward(u, ucom); ucom &= ~(1 << u);
			BF128 w = unsolved_cells & units3xBM[u],
				wd1 = w & dm[d1], wd2 = w & dm[d2];
			if (!(wd1 == wd2)) continue;
			// hidden pair u,d1,d2 look for singles
			for (int id = 0; id < 9; id++) {
				BF128 wd2 = (w & dm[id]) - wd1;
				if (wd2.Count96() == 1) {// single to assign
					register int cell = wd2.getFirstCell();
					twass.Add(cell, id);
				}
			}

		}
	}

	if (twass.nt) {
		serate.SetRating(20);
		twass.DoAss();		return twass.nt;
	}
	else return 0;
}
int SOLV81::R23() {// single in cell
	twass.nt = 0;
	BF128FROM384(w1, 1, s_uns);// BF128 singles in cells
	BF128 w = unsolved_cells & w1;
	if (w.isEmpty())return 0;
	int tc[81], ntc = w.Table3X27(tc);
	for (int i = 0; i < ntc; i++) {
		int cell = tc[i], dig;
		bitscanforward(dig, cells[cell]);// get the dig
		Assign(dig, cell);
	}
	serate.SetRating(23);
	return 1;
}
int SOLV81::R25() { // Hidden triplet, fix
	twass.nt = 0;
	for (int iu = 0; iu < 27; iu++) {// 27 units
		int f = GetFloors(s_uns23,iu );
		BF128 w = unsolved_cells & units3xBM[iu];
		for (int ifl = 0; ifl < 84; ifl++) {
			int fl = floors_3d[ifl];
			if ((fl & f) != fl) continue; // no hidden triplet
			int d1, d2,d3;
			bitscanforward(d1, fl); fl ^= 1 << d1;
			bitscanreverse(d2, fl);
			bitscanforward(d3, fl);			
			BF128 wd = w & ((dm[d1] | dm[d2]) | dm[d3]);
			if (wd.Count96() != 3) continue;
			// hidden pair iu,d1,d2 look for singles
			for (int id = 0; id < 9; id++) {
				BF128 wd2 = (w & dm[id]) - wd;
				if (wd2.Count96() == 1) {// single to assign
					register int cell = wd2.getFirstCell();
					twass.Add(cell, id);
				}
			}
		}
	}
	if (twass.nt) {
		serate.SetRating(25);
		twass.DoAss();		return twass.nt;
	}
	else return 0;	return 0;
}

int t_row_imini[9] = {
	0770,0707,077,0770000,0707000,077000,
	0770000000,0707000000,077000000 };
int t_box_imini[9] = {
	07007000,070070000,0700700000,
	07000007,070000070,0700000700,
	07007,070070,0700700 };
int SOLV81::R_C_Fix(BF128 w, int id, int ib,int rc, int diag) {
	int iret = 0;
	register uint32_t A = w.bf.u32[ib], Ar = A,
		Sh  = (TSM[A & X9] | TSM[(A >> 9) & X9] << 3
			| TSM[(A >> 18)] << 6);
	A &= TCM[Sh ];// if 0 bug not expected here
	if (!A) { 
		cout << Char27out(Ar) << "bug r26 28" << endl; serate.stop = 1; return 0;
	}
	if (Ar == A) return 0;// nothing expected here
	//get single mini in row and boxes
	// p3r_32[9] = 	07,   070,    0700,
	// p3b_32[9] =  0111, 0222, 0444,
	int rs = 0, bs = 0, imini;
	for (int i = 0; i < 3; i++) {
		register int r = Sh & p3r_32[i], x = Sh & p3b_32[i];
		if (_popcnt32(r) == 1) rs |= r;
		if (_popcnt32(x) == 1) bs |= x;
	}
	if(rc&1){// box single not row single rows cleaned
		register int bss = bs & ~rs;
		if (bss) 	for (int i = 0; i < 3; i++) {
			register int bssr = bss & p3r_32[i];
			if (bssr) {
				bitscanforward(imini, bssr);
				register int K = Ar & t_row_imini[imini];
				if(diag)CleanBandDiag(id, ib, K);
				else CleanBand(id, ib, K);
				serate.SetRating(26);iret++;	}
		}		
	}
	if (rc & 2) {// rc single not box single box cleaned
		register int rss = rs & ~bs;
		if (rss) 	for (int i = 0; i < 3; i++) {
			register int rssr = rss & p3b_32[i];
			if (rssr) {
				bitscanforward(imini, rssr);
				register int K = Ar & t_box_imini[imini];
				if (diag)CleanBandDiag(id, ib, K);
				else CleanBand(id, ib, K);
				serate.SetRating(28);	iret++;	}
		}		
	}	
	return iret;
}
int SOLV81::R26 () {// locked in RC, no fix
	int iret = 0;
	int b2[3] = { 1,0,0 }, b3[3] = { 2,2,1 };
	for (int id = 0; id < 9; id++) {// 9 digits
		BF128 w = dm[id], wdiag = dmd[id];
		if (w.Count96() <= 12) continue;
		for (int ib = 0; ib < 3; ib++) // 3 bands
			iret += R_C_Fix(w, id, ib, 1, 0);
		for (int ib = 0; ib < 3; ib++) // 3 bands
			iret += R_C_Fix(wdiag, id, ib, 1, 1);
	}
	return iret;
}
int SOLV81::R28() {// locked in box, no fix
	int iret = 0;
	int b2[3] = { 1,0,0 }, b3[3] = { 2,2,1 };
	//ImageCandidatsShort();
	for (int id = 0; id < 9; id++) {// 9 digits
		BF128 w = dm[id], wdiag = dmd[id];
		if (w.Count96() <= 12) continue;
		for (int ib = 0; ib < 3; ib++) // 3 bands
			iret += R_C_Fix(w, id, ib, 2, 0);
		for (int ib = 0; ib < 3; ib++) // 3 bands
			iret += R_C_Fix(wdiag, id, ib, 2, 1);
	}
	return iret;
}
int SOLV81::R26_28() {// locked anywhere, no fix
	int iret= 0;
	int b2[3] = { 1,0,0 }, b3[3] = { 2,2,1 };
	for (int id = 0; id < 9; id++) {// 9 digits
		BF128 w = dm[id], wdiag=dmd[id];
		if (w.Count96() <= 12) continue;
		for (int ib = 0; ib < 3; ib++) // 3 bands
			iret += R_C_Fix(w, id, ib, 1, 0);
		for (int ib = 0; ib < 3; ib++) // 3 bands
			iret += R_C_Fix(wdiag, id, ib, 1, 1);
	}
	return iret;
}
int SOLV81::R30U(int iu) {
	uint32_t cleandone = 0,  bitiu = 1 << iu;
	BF128 uc = unsolved_cells & units3xBM[iu];
	BF128 uc2 = uc & solve.sets.c2345[0];
	int tc[10], ntc = uc2.Table3X27(tc);
	if (ntc < 2) return 0;
	for (int i = 0; i < (ntc - 1); i++) {
		int c1 = tc[i], c1v = cells[c1], d1, d2;
		bitscanforward(d1, c1v);
		bitscanreverse(d2, c1v);
		BF128 cx1; cx1.SetAll_0(); cx1.Set_c(c1);
		for (int j = i+1; j < ntc; j++) {
			int c2 = tc[j], c2v = cells[c2];
			if (c2v != c1v) continue;
			BF128 cx2 = cx1; cx2.Set_c(c2);
			if (!(s_uns[2].bf.u32[d1] & bitiu)) {// not a bi value set
				BF128 clx = (dm[d1] & uc) - cx2;
				cleandone = 1;	Clean(d1, clx);
			}
			if (!(s_uns[2].bf.u32[d2] & bitiu)) {// not a bi value set
				BF128 clx = (dm[d2] & uc) - cx2;
				cleandone = 1;	Clean(d2, clx);
			}

		}
	}
#ifdef SEROUT
	if (cleandone) {	cout << "active nake pair unit " << iu+1 << endl;	 }
#endif


	return  cleandone;
}
int SOLV81::R30() {// NakedPair
	//ImageCandidatsShort();
	int iret = 0;	
	for (int iu = 0; iu < 27; iu++) if(serate.activeunits & (1<<iu))
		iret += R30U(iu);
	if (iret) 		serate.SetRating(30);
	return iret;
}
int SOLV81::R32D(int d) {
	int ubivs = sr_uns[2].bf.u32[d] & 0777777,ideb324=27*d;
	if (_popcnt32(ubivs)<2) return 0;// 2 rows or 2 cols un assigned
	// search rows
	int ubivrs = ubivs & 0777, tr[9], cleandone = 0, ntr = Table32(tr,  ubivrs);
	if(ntr>1){
		for (int i1 = 0; i1 < ntr - 1; i1++) {
			int i1_324 = ideb324 + tr[i1];// index to s_b324
			register S_B324& s1 = s_b324[i1_324];
			int col1a = tcellsrcb3[s1.c1][1], col1b = tcellsrcb3[s1.c2][1];
			for (int i2 =i1+1; i2 < ntr; i2++) {
				int i2_324 = ideb324 + tr[i2];// index to s_b324
				register S_B324& s2 = s_b324[i2_324];
				int col2a = tcellsrcb3[s2.c1][1], col2b = tcellsrcb3[s2.c2][1];
				if (col1a == col2a && col1b == col2b) {//Xwing rows
					BF128 wdncl = s1.dbf | s2.dbf;//don't clear
					int b1 = 1 << col1a, b2 = 1 << col1b;
					//cout << "this is Xwing row " << (ubivs & b1) << (ubivs & b2) << endl;
					if (!(ubivs & b1)) {// not a bi value set
						BF128 clx = (dm[d] &  units3xBM[col1a])-wdncl;
						//NameBf128List("clean col1a", clx);
						cleandone = 1;	Clean(d, clx);
					}
					if (!(ubivs & b2)) {// not a bi value set
						BF128 clx = (dm[d] & units3xBM[col1b])-wdncl;
						//NameBf128List("clean col1b", clx);
						cleandone = 1;	Clean(d, clx);
					}
				}
			}
		}
	}
	// search columns
	int ubivcs = ubivs & 0777000, tc[10], ntc=Table32(tc, ubivcs);
	if (ntc > 1) {
		//cout << "ntc" << ntc << endl;
		for (int i1 = 0; i1 < ntc - 1; i1++) {
			int i1_324 = ideb324 + tc[i1];// index to s_b324
			register S_B324& s1 = s_b324[i1_324];
			int row1a = tcellsrcb3[s1.c1][0], row1b = tcellsrcb3[s1.c2][0];
			//cout << "first col"; s_b324[i1_324].Out();
			for (int i2 = i1 + 1; i2 < ntc; i2++) {
				int i2_324 = ideb324 + tc[i2];// index to s_b324
				//cout << "second col"; s_b324[i2_324].Out();
				register S_B324& s2 = s_b324[i2_324];
				int row2a = tcellsrcb3[s2.c1][0], row2b = tcellsrcb3[s2.c2][0];
				if (row1a == row2a && row1b == row2b) {//Xwing column
					int b1 = 1 << row1a, b2 = 1 << row1b;
					BF128 wdncl = s1.dbf | s2.dbf;//don't clear
					//cout << "this is Xwing col " << (ubivs & b1) << (ubivs & b2) << endl;
					if (!(ubivs & b1)) {// not a bi value set
						BF128 clx = (dm[d] & units3xBM[row1a])-wdncl;
						//NameBf128List("clean row1a", clx);
						cleandone = 1;	Clean(d, clx);
					}
					if (!(ubivs & b2)) {// not a bi value set
						BF128 clx = (dm[d] & units3xBM[row1b]) -wdncl;
						//NameBf128List("clean row1b", clx);
						cleandone = 1;	Clean(d, clx);
					}
				}
			}
		}
	}
#ifdef SEROUT
	if (cleandone) { cout << "active Xwing digit " << d + 1 << endl; }
#endif
	return cleandone;

}
int SOLV81::R32() {// XWing
	int iret = 0;
	for (int id = 0,bit=1; id < 9; id++,bit<<=1) {// 9 digits
		if (!(serate.activedigits & bit)) continue;
		iret += R32D(id);

	}
	if (iret) serate.SetRating(32);
	return iret;
}
int SOLV81::R34U(int iu) {
	//cout << "34 hidden pair try unit " << iu << endl;
	int tdi[9], ntdi = 0, iret = 0,bitu=1<<iu;
	// catch digit pair in unit
	for (int i = 0; i < 9; i++)
		if(sr_uns[2].bf.u32[i]&bitu) 	tdi[ntdi++] = i;
	if (ntdi < 2) return 0;// no hidden pair
	for (int i = 0; i < ntdi - 1; i++) {
		register int di = tdi[i];
		register S_B324& si = s_b324[27*di+iu];
		BF128 wi = si.dbf;
		if (iu > 17) {// not a box if also r/c
			int u_s = tcellsrcb[si.c1] & tcellsrcb[si.c2];
			if (u_s != bitu) continue; // dangerous redundancy
		}
		//si.Out();		NameBf128List("wi", wi);

		for (int j = i + 1; j < ntdi; j++) {
			register int dj = tdi[j];
			register S_B324& sj = s_b324[27 * dj + iu];
			BF128 wj = sj.dbf;
			if (wi == wj) {// hidden pair?? if clean
				//sj.Out();		NameBf128List("wj", wi);
				for (int id = 0; id < 9; id++) {
					if (id == di || id == dj) continue;
					BF128 wc = wi & dm[id];
					if (wc.isNotEmpty()) {
						Clean(id, wc);
						iret++;
					}
				}
			}
		}
	}
	return iret;
}

int SOLV81::R34() {// HiddenPair
	//ImageCandidatsShort();
	//cout << Char27out(serate.activeunits)<< "try 34 " << endl;
	//ImageCandidatsShort();
	int iret = 0;
	for (int iu = 0; iu < 27; iu++) if (serate.activeunits & (1 << iu))
		iret += R34U(iu);
	if (iret) {
		serate.SetRating(34);
		//ImageCandidatsShort();
	}

	return iret;
}
int SOLV81::R36U(int iu) {// naked triplet in unit
	uint32_t cleandone = 0;
	uint32_t bitiu = 1 << iu;
	BF128 uc = unsolved_cells & units3xBM[iu];
	//solve.sets.ccum34[0];// cells 23
	BF128 uc2 = uc & (solve.sets.ccum34[0]),// cells 2/3 digits
		x=uc2;
	char ws[82]; ws[81] = 0;
	//need 3 out of  all cells  unsolved 2/3 digits 
	while (x.Count96() >= 3) {//get first cell
		int c1 = x.getFirstCell(), c1v = cells[c1];
		x.Clear_c(c1);
		BF128 y = x;
		while (y.Count96() >= 2) {// get second cell maxi 3 digits
			int c2 = y.getFirstCell(), c2v = cells[c2],
				v12=c1v|c2v,c3;
			y.Clear_c(c2);
			if (_popcnt32(v12) > 3) continue;
			BF128 z=y;
			while ((c3=z.getFirstCell())>=0) {// get third
				int v123 = v12 | cells[c3];
				z.Clear_c(c3);
				if (_popcnt32(v123) > 3) continue;
				// we have a naked triplet can have clean
				BF128 trip; trip.SetAll_0();
				trip.Set_c(c1); trip.Set_c(c2); trip.Set_c(c3);
				for (int i = 0; i < 9; i++) {
					if (!(v123 & (1 << i))) continue;
					BF128 dmi = (dm[i] & units3xBM[iu]) - trip;
					if (dmi.isNotEmpty()) {
						cleandone = 1;	Clean(i, dmi);
					}
				}
			}
		}
	}
#ifdef SEROUT
	if (cleandone) cout << iu + 1 << " unit active NP3 " << endl;
#endif
	return  cleandone;
}
int SOLV81::R36() {// Naked_triplet
	int iret = 0;
	for (int iu = 0; iu < 27; iu++) if (serate.activeunits & (1 << iu))
		iret += R36U(iu);
	if (iret) 		serate.SetRating(36);
	return iret;
}
int SOLV81::R38D(int d, int diag) {// swordfish
	int tri[9], tr[9], ntr = 0, iret = 0;
	BF128 w;
	if (diag) w = dmd[d] & unsdiag;
	else w = dm[d] & unsolved_cells;
	for (int i = 0; i < 9; i++){
		register uint32_t n = (w & units3xBM[i]).Count96();
		if (n && n <= 3) {
			int ib = i / 3, ir = i - 3 * ib;
			tri[ntr] = i;
			tr[ntr++] = (w.bf.u32[ib] >> 9 * ir) & 0x1ff;// row
		}
	}
	if (ntr < 3) return 0;
	for (int i = 0; i < ntr - 2; i++) {
		register int a = tr[i];
		for (int j = i + 1; j < ntr-1; j++) {
			register int ab = tr[j]|a;
			if (_popcnt32(ab) != 3) continue;// not swordfish
			for (int k = j + 1; k < ntr; k++) {
				tr[k];
				if (!((tr[k]| ab)==ab))continue;//must be 3 columns at the end
				int c1, c2, c3,x=ab;
				//cout << "gosw" << endl;
				bitscanforward(c1, ab);
				bitscanreverse(c2, ab);
				x ^= 1 << c1; bitscanforward(c3, x);
				BF128 wr = units3xBM[tri[i]]; wr |= units3xBM[tri[j]];
				BF128 wc = units3xBM[c1 + 9]; wc |= units3xBM[c2 + 9];
				wr |= units3xBM[tri[k]]; wc |= units3xBM[c3 + 9];
				wr &= w; wc &= w;	if (wr != wc) {
					wc -= wr;
					if (diag)CleanDiag(d, wc);
					else Clean(d, wc);
					iret++;
				}
			}
		}
	}
	return iret;
}
int SOLV81::R38() {// swordfish
	int iret = 0;
	for (int id = 0; id < 9; id++) {// 9 digits
		if (!(serate.activedigits & (1 << id))) continue;
		iret += R38D(id, 0) | R38D(id, 1);
	}
	if (iret) serate.SetRating(38);
	return iret;
}
int SOLV81::R40U(int iu) {// hidden triplet
	BF128 wu = unsolved_cells & units3xBM[iu];
	int tui[9], ntui = 0;
	int iret = 0, cleandone = 0,bitu=1<<iu;
	for (int i = 0; i < 9; i++)  // 9 digits count <=3
		if((s_uns23.bf.u32[i]&bitu)) tui[ntui++] = i;
	
	// all digits of unit unsolved 2/3 cells 
	for (int i = 0; i < ntui - 2; i++) {
		int d1 = tui[i];
		BF128 mu1 = wu & dm[d1];
		for (int j=i+1; j < ntui - 1; j++) {
			int d2 = tui[j];
			BF128 mu12 =mu1 |( wu & dm[d2]);
			if (mu12.Count96() > 3) continue;
			for (int k = j + 1; k < ntui; k++) {
				int d3 = tui[k];
				BF128 mu3 = wu & dm[d3];
				if ((mu3 - mu12).isNotEmpty()) continue;
				// HP3 see if active
				for (int i = 0; i < 9; i++) {
					if ((i == d1) || (i == d2) || (i == d3)) continue;
					BF128 z = (wu & dm[i]) & mu12;
					if (z.isNotEmpty()) {
						cleandone = 1;	Clean(i, z);
					}
				}
			}
		}
	}
#ifdef SEROUT
	if (cleandone) {
		cout << iu + 1 << " unit active HP3 " << endl;
	}
#endif
	return  cleandone;
}
int SOLV81::R40() {// hidden_triplet
	//cout << " entry 40 HP" << endl;
	int iret = 0;
	for (int iu = 0; iu < 27; iu++) if (serate.activeunits & (1 << iu))
		iret += R40U(iu);
	if (iret) 		serate.SetRating(40);
	return iret;
}
// must be in band or stack
int SOLV81::R44BS(int ibs) {// B/S XYZ Wing
	int  c1, c2, c3, c1v, c2v,c3v, d1, d2, d3;
	BF128 w2 = solve.sets.c2345[0] & band3xBM[ibs];
	BF128 w3 = solve.sets.c2345[1] & band3xBM[ibs];
	while ((c1 = w3.getFirstCell()) >= 0) {// try each cell as pivot
		w3.Clear_c(c1);
		c1v = c2v = cells[c1];
		//cout << Char9out(c1v) << " cell " << c1 + 1 << endl;
		BF128 ss = cell_z3x[c1];
		bitscanforward(d1, c1v); c2v ^= 1 << d1;
		bitscanforward(d2, c2v);
		bitscanreverse(d3, c2v);
		// now all cells biv of the 3 digits seen
		int box = tcellsrcb3[c1][2];
		BF128 xd12 = ((dm[d1] & dm[d2]) & w2) & ss,
			xd13 = ((dm[d1] & dm[d3]) & w2) & ss,
			xd23 = ((dm[d2] & dm[d3]) & w2) & ss,
			xall = (xd12 | xd13) | xd23,
			xbox=xall&units3xBM[box];
		if (xbox.Count96() != 1)continue;
		if (xall.Count96() < 2)continue;
		c3 = xbox.getFirstCell();
		c2 = (xall - xbox).getFirstCell();
		c2v = cells[c2]; c3v = cells[c3];
		if (c2v == c3v) continue;
		int bitd = c2v & c3v,dx;
		bitscanforward(dx, bitd);
		BF128 zc=dm[dx]& units3xBM[box];
		zc &= cell_z3x[c2]; zc.Clear_c(c1); zc.Clear_c(c3);
		if (zc.isNotEmpty()) {
			Clean(dx, zc);
			return 1; //  only one per band stack
		}
	}
	return 0;
}
int SOLV81::R44() {// XYZ Wing only one per cycle
	for (int ibs = 0; ibs < 6; ibs++){
		if (R44BS(ibs)) {
			serate.SetRating(44);return 1;}
	}
	return 0;
}
// 45... in ur_ul
int SOLV81::R50U(int iu) {// naked quad in unit
	//cout << "n4 iu=" << iu + 1 << endl;
	uint32_t cleandone = 0;
	BF128 x = solve.sets.ccum34[1] & units3xBM[iu]; //cells  2 3 4
	while (x.Count96() >= 4) {//get first cell
		int c1 = x.getFirstCell(), c1v = cells[c1];
		x.Clear_c(c1);
		BF128 y2 = x;
		while (y2.Count96() >= 3) {// get second cell  
			int c2 = y2.getFirstCell(), c2v = cells[c2],
				v12 = c1v | c2v;
			y2.Clear_c(c2);
			if (_popcnt32(v12) > 4) continue;
			BF128 y3 = y2;
			while (y3.Count96() >= 2) {// get third
				int c3 = y3.getFirstCell(),
				    v123 = v12 | cells[c3],c4;
				y3.Clear_c(c3);
				if (_popcnt32(v123) > 4) continue;
				BF128 y4 = y3;
				while ((c4 = y4.getFirstCell()) >= 0) {// get third
					int v1234 = v123 | cells[c4];
					y4.Clear_c(c4);
					if (_popcnt32(v1234) > 4) continue;
					// we have a naked quad can have clean
					BF128 quad; quad.SetAll_0();
					quad.Set_c(c1); quad.Set_c(c2); 
					quad.Set_c(c3); quad.Set_c(c4);
					for (int i = 0; i < 9; i++) {
						if (!(v1234 & (1 << i))) continue;
						BF128 dmi = (dm[i] & units3xBM[iu]) - quad;
						if (dmi.isNotEmpty()) {
							cleandone = 1;	Clean(i, dmi);
						}
					}
				}
			}
		}
	}
#ifdef SEROUT
	if (cleandone) cout << iu + 1 << " unit active NP4 " << endl;
#endif
	return  cleandone;
}
int SOLV81::R50() {// Naked_quad
	//cout << "doer50 n4" << endl;
	int iret = 0;
	for (int iu = 0; iu < 27; iu++) if (serate.activeunits & (1 << iu))
		iret += R50U(iu);
	if (iret) 		serate.SetRating(50);
	return iret;
}
int SOLV81::R52D(int d, int diag) {// jellyfish
	//char ws[82]; ws[81] = 0;
	int tri[9], tr[9], ntr = 0, iret = 0;
	BF128 w;
	if (diag) w = dmd[d] & unsdiag;
	else w = dm[d] & unsolved_cells;
	for (int i = 0; i < 9; i++) {
		register uint32_t n = (w & units3xBM[i]).Count96();
		if (n && n <= 4) {
			//cout << i << "ok n "<<n << endl;
			int ib = i / 3, ir = i - 3 * ib;
			tri[ntr] = i;
			tr[ntr++] = (w.bf.u32[ib] >> 9 * ir) & 0x1ff;// row
		}
	}
	if (ntr < 4) return 0;
	//cout << " jelly ntr=" << ntr << endl;
	for (int i = 0; i < ntr - 3; i++) {
		register int a = tr[i];
		for (int j = i + 1; j < ntr - 2; j++) {
			register int ab = tr[j] | a;
			if (_popcnt32(ab)  > 4) continue;// not jellyf
			for (int k = j + 1; k < ntr-1; k++) {
				register int abc = tr[k] | ab;
				if (_popcnt32(abc) > 4) continue;// not jellyfish				
				for (int l = k + 1; l < ntr; l++) {
					register int a4 = tr[l] | abc;
					if (_popcnt32(a4) != 4)continue;//must be 4 columns at the end
					int c1, c2, c3,c4, x = a4;
					//cout <<Char9out(a4)<< "gojelly d "<<d+1   << " diag " <<diag << endl;
					bitscanforward(c1, x);
					bitscanreverse(c2, x);
					x ^= 1 << c1; x ^= 1 << c2;
					bitscanforward(c3, x);
					bitscanreverse(c4, x);
					BF128 wr = units3xBM[tri[i]]; wr |= units3xBM[tri[j]];
					BF128 wc = units3xBM[c1 + 9]; wc |= units3xBM[c2 + 9];
					wr |= units3xBM[tri[k]]; wc |= units3xBM[c3 + 9];
					wr |= units3xBM[tri[l]]; wc |= units3xBM[c4 + 9];
					wr &= w; wc &= w;	
					if (wr != wc) {
						wc -= wr;
						if (diag)CleanDiag(d, wc);
						else Clean(d, wc);
						iret++;
					}
				}
			}
		}
	}

#ifdef SEROUT
	if (iret) cout << "jelly fishh digit "<<d+1    << endl;

#endif	
	return iret;
}
int SOLV81::R52() {// jellyfish
	int iret = 0;
	for (int id = 0; id < 9; id++) {// 9 digits
		if (!(serate.activedigits & (1 << id))) continue;
		iret += R52D(id, 0) | R52D(id, 1);
	}
	if (iret) serate.SetRating(52);
	return iret;
}
int SOLV81::R54U(int iu) {// hidden quad
	int tui[9], ntui = 0,
		iret = 0, cleandone = 0, bitu = 1 << iu;
	BF128 wu = unsolved_cells & units3xBM[iu];
	for (int i = 0; i < 9; i++) { // 9 digits count <=3
		if ((s_uns24.bf.u32[i] & bitu)) tui[ntui++] = i;
	}
	// all digits of unit unsolved 2/4 cells 

	for (int i = 0; i < ntui - 3; i++) {
		int d1 = tui[i];
		BF128 mu1 = wu & dm[d1];
		for (int j = i + 1; j < ntui - 2; j++) {
			int d2 = tui[j];
			BF128 mu12 = mu1 | (wu & dm[d2]);
			if (mu12.Count96() > 4) continue;
			for (int k = j + 1; k < ntui-1; k++) {
				int d3 = tui[k];
				BF128 mu123 = mu12 | (wu & dm[d3]);
				if (mu123.Count96() > 4) continue;
				for (int l = k + 1; l < ntui; l++) {
					int d4 = tui[l];
					BF128 m4 = mu123 | (wu & dm[d4]);
					if (m4.Count96() != 4) continue;
					for (int i = 0; i < 9; i++) {
						if ((i == d1) || (i == d2) 
							|| (i == d3) || (i == d4)) continue;
						BF128 z = (wu & dm[i]) & m4;
						//cout << z.String3X(ws) << " z d= "<<i+1 << endl;
						if (z.isNotEmpty()) {
							cleandone = 1;	Clean(i, z);
						}
					}
				}
			}
		}
	}
#ifdef SEROUT
	if (cleandone) {
		cout << iu + 1 << " unit active HP4 " << endl;
	}
#endif
	return  cleandone;
}
int SOLV81::R54() {// hidden_quad
	//cout << " entry 54 HP4" << endl;
	int iret = 0;
	for (int iu = 0; iu < 27; iu++) if (serate.activeunits & (1 << iu))
		iret += R54U(iu);
	if (iret) 		serate.SetRating(54);
	return iret;
}

// bugs see bugs file
// pair triplet exclusion see the file
// xchains see xchain file
// ychains see ychain file
int SOLV81::R70() {	return xybiv.R70();}

