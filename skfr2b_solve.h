#include "skfr2a_update_cpp.h"

#include "skfr2c_solveSerate.h"
#include "skfr2c_solv81_cpp.h"

//===================================                solve functions

int SOLVE::Init(char* ze) {
	memcpy(puz, ze, 81); puz[81] = 0;
	if (!SkbfCheckValidityQuick(puz)) {
		cout << ze << "not valid" << endl;
		return 1;
	}
	if (opp&1) {
		for (int i = 0; i < 81; i++) cout << pzhe->gsol[i] + 1;
		cout << " sol returned" << endl;
	}
	memcpy(g0, pzhe->gsol, sizeof g0);
	sv81w.Init(g0);
	//if(sgo.vx[2]>1)cout << puz << "ok to go" << endl;
	if (sv81w.GoSudoku(puz)) {
		cout <<puz<< " init failed" << endl;
		return 1;
	}
	if (opp&1) {
		cout << "pm at start" << endl;
		sv81w.ImageCandidats(1);
	}
	return 0;
}
void SOLVE::Clean(int dig, BF128& c) { sv81w.Clean(dig, c); }
void SOLVE::CleanCell(int cell,int digs) { sv81w.CleanCell(cell,digs); }

int SOLVE::SinglesAtStart() {
	int a = sv81w.unsolved_cells.Count96();
	sv81w.DoSingles();
	return  (a == sv81w.unsolved_cells.Count96());
}
#ifdef DESKON
int  SOLVE::Backdoor1() {
	if (sgo.vx[2] > 1)sv81w.ImageCandidats(1);
	int tuns[80], ntun = sv81w.unsolved_cells.Table3X27(tuns);
	if (!ntun) {
		cout << "already solved" << endl;
		return 82;
	}
	int back = -1;
	for (int i = 0; i < ntun; i++) {
		int cell = tuns[i], dig = g0[cell];
		//cout << "try " << dig + 1 << " " << cell + 1 << endl;
		sv81step[0] = sv81w;
		sv81step[0].Assign(dig, cell);
		sv81step[0].DoSingles();
		if (sv81step[0].unsolved_cells.isEmpty()) {
			back = cell; break;
		}
	}
	return back;
}
uint32_t  SOLVE::Backdoor2() {
	//if (sgo.vx[2] > 1)sv81w.ImageCandidats(1);
	int tuns[80], ntun = sv81w.unsolved_cells.Table3X27(tuns);
	//cout << "backdoor 2 ntun=" << ntun << endl;
	if (!ntun) return 0xfe;	
	for (int i = 0; i < ntun-1; i++) {
		int cell = tuns[i], dig = g0[cell];
		sv81step[0] = sv81w;
		sv81step[0].Assign(dig, cell);
		sv81step[0].DoSingles();
		if (sv81step[0].unsolved_cells.isEmpty()) return 0xfe;// backdoor1
		for (int i2 =i+1; i2 < ntun; i2++) {
			int cell2 = tuns[i2], dig2 = g0[cell2];
			sv81step[1] = sv81step[0];
			sv81step[1].Assign(dig2, cell2);
			sv81step[1].DoSingles();
			if (sv81step[1].unsolved_cells.isEmpty()) 
				return  cell2<<8 | cell; 			
		}
	}
	return 0xff;
}
int  SOLVE::IsTE1() {
	//if (sgo.vx[2] > 1)cout << " entry IsTE1" << endl;
	//if (sgo.vx[2] > 1)sv81w.ImageCandidats(1);
	step = 0;
	int nclear = 0;
	while (++step<30) {// try expand / clear of all "false" using singles expansion
		int loop = 0;
		int tuns[80], ntun = sv81w.unsolved_cells.Table3X27(tuns);
		if (!ntun) return -1;// already solved
		for (int i = 0; i < ntun; i++) {
			int cell = tuns[i], digtrue = g0[cell];
			int  r = sv81w.cells[cell], bit = 1 << digtrue; // current digit status of the cell
			r ^= bit;
			const char* tx = t512v[r]; // list of digits in the cell
			int ix = _popcnt32(r);// new count also index for old count
			for (int i = 0; i < ix; i++) {
				int digfalse = tx[i] - '1';
				//if (sgo.vx[2] > 1)cout << "try false  " << digfalse + 1 << " " << cell + 1 << endl;
				sv81step[0] = sv81w;
				sv81step[0].Assign(digfalse, cell);
				if (sv81step[0].DoSinglesTE()) {
					loop = 1;
					nclear++;
					if(sv81w.Clear(digfalse, cell)) return -1; // bug if happen
				}
			}
		}
		if (!loop) return 1;
		//if (sgo.vx[2] > 1)cout << "end step " << step << endl;
		//if (sgo.vx[2] > 1)sv81w.ImageCandidats(1);
		sv81w.DoSingles();
		if (sv81w.unsolved_cells.isEmpty())return 0;
	}
	return (1+nclear);
}
int  SOLVE::IsTridagon() {
	return sv81w.IsPossibleTridagon();
	//return 0;
}
#endif
int  SOLVE::SolveMinis() {
	minis.InitSolPerDigit(g0);
	//minis.DumpSolsPerDigit1();
	if (minis.Build(*this)) return 1;
	//minis.Dump1();
	return 0;
}
void SOLVE::SetsBuild() {
	if (solve.opp & 4)cout << "SetsBuild() " << endl;
	sets.Build(*this);
}
int SOLVE::SolveUnits2c() {
	uint32_t cleandone = 0;
	for (int iu = 0; iu < 27; iu++) {
		//if (opp & 4)cout << "try iu =" << iu+1 << endl;
		uint32_t bitiu = 1 << iu;
		BF128 uc = sv81w.unsolved_cells & units3xBM[iu];
		BF128 uc2 = uc & solve.sets.c2345[0];
		if (uc2.Count96() < 2) continue;
		while (1) {
			int c1 = uc2.getFirstCell(), c1v = solve.sv81w.cells[c1];
			//if (opp & 4)cout << " try cell " << c1 + 1 << endl;
			uc2.Clear_c(c1);
			BF128 uc2b = uc2;
			int tc[10], ntc = uc2b.Table3X27(tc);
			for (int ic2 = 0; ic2 < ntc; ic2++) {
				int c2 = tc[ic2], c2v = solve.sv81w.cells[c2] ;
				if (c2v != c1v) continue;
				uc2.Clear_c(c2);// forget it now
				int d1, d2;
				bitscanforward(d1, c1v);
				bitscanreverse(d2, c1v);
				if (opp & 4)cout << iu + 1 << " " << d1 + 1 << " " << d2 + 1 << " iu digits to see cells" << endl;
				DSETS& ds1 = solve.sets.ds[d1], & ds2 = solve.sets.ds[d2];
				uint32_t uds1 = ds1.d234m.bf.u32[0],
					uds2 = ds2.d234m.bf.u32[0],udsc=uds1&uds2;
				if (udsc & bitiu) 	continue;// no clearing
				BF128 cx; cx.SetAll_0(); cx.Set_c(c1); cx.Set_c(c2);
				BF128 clx = ds1.rcb[iu] - cx;
				if (clx.isNotEmpty()) {
					if (opp & 4)cout << "clean d1 iu="<<iu << endl;
					cleandone = 1;
					Clean(d1, clx);
				}
				clx = ds2.rcb[iu] - cx;
				if (clx.isNotEmpty()) {
					if (opp & 4)cout << "clean d2 iu=" << iu << endl;
					cleandone = 1;
					Clean(d2, clx);
				}
			}
			if (uc2.Count96() < 2) break;
		}
	}
	if (cleandone) {
		cout << "cleandone on cells loop" << endl;
		return 1;
	}
	return  0;
}
int SOLVE::SolveUnits2h() {
	uint32_t cleandone = 0;
	for (int iu = 0; iu < 27; iu++) {
		//if (opp & 4)cout << "try iu =" << iu + 1 << endl;
		uint32_t bitiu = 1 << iu;
		BF128 uc = sv81w.unsolved_cells & units3xBM[iu];

		for (int ifl = 0; ifl < 36; ifl++) {
			int fl = floors_2d[ifl],d1,d2;
			bitscanforward(d1, fl);		bitscanreverse(d2, fl);
			DSETS& ds1 = solve.sets.ds[d1], & ds2 = solve.sets.ds[d2];
			uint32_t uds1 = ds1.d234m.bf.u32[0],
				uds2 = ds2.d234m.bf.u32[0], udsc = uds1 & uds2;
			if (!(udsc & bitiu) )	continue;// must be both pair in unit
			BF128 sd1 = ds1.rcb[iu], sd2 = ds2.rcb[iu];
			if (sd1 != sd2) continue;// not same cells
			if (opp & 4)cout << iu + 1 << " " << d1 + 1 << " " << d2 + 1 << " go clean" << endl;

			int c1 = sd1.getFirstCell(), c2 = sd1.getLastCell();
			int v1 = solve.sv81w.cells[c1]& ~fl ,
				v2 = solve.sv81w.cells[c2] & ~fl;
			if (v1) {
				if (opp & 4)cout << "clean c1 "<<c1 << endl;
				cleandone = 1;
				CleanCell(c1,v1);
			}
			if (v2) {
				if (opp & 4)cout << "clean c2 "<<c2 << endl;
				cleandone = 1;
				CleanCell(c2, v2);
			}
		}
	}
	if (cleandone) {
		cout << "cleandone on hidden pairs loop" << endl;
		return 1;
	}
	return  0;
}
int SOLVE::SolveUnits3c() {
	uint32_t cleandone = 0;
	for (int iu = 0; iu < 27; iu++) {
		cout << "try iu =" << iu + 1 << endl;
		uint32_t bitiu = 1 << iu;
		BF128 uc = sv81w.unsolved_cells & units3xBM[iu];
		BF128 uc2 = uc & solve.sets.c2345[0];
		if (uc2.Count96() < 2) continue;
		while (1) {
			int c1 = uc2.getFirstCell(), c1v = solve.sv81w.cells[c1];
			cout << " try cell " << c1 + 1 << endl;
			uc2.Clear_c(c1);
			BF128 uc2b = uc2;
			int tc[10], ntc = uc2b.Table3X27(tc);
			for (int ic2 = 0; ic2 < ntc; ic2++) {
				int c2 = tc[ic2], c2v = solve.sv81w.cells[c2];
				if (c2v != c1v) continue;
				uc2.Clear_c(c2);// forget it now
				int d1, d2;
				bitscanforward(d1, c1v);
				bitscanreverse(d2, c1v);
				cout << iu + 1 << " " << d1 + 1 << " " << d2 + 1 << " iu digits to see cells" << endl;
				DSETS& ds1 = solve.sets.ds[d1], & ds2 = solve.sets.ds[d2];
				uint32_t uds1 = ds1.d234m.bf.u32[0],
					uds2 = ds2.d234m.bf.u32[0], udsc = uds1 & uds2;
				if (udsc & bitiu) 	continue;// no clearing
				BF128 cx; cx.SetAll_0(); cx.Set_c(c1); cx.Set_c(c2);
				BF128 clx = ds1.rcb[iu] - cx;
				if (clx.isNotEmpty()) {
					cout << "clean d1" << endl;
					cleandone = 1;
					Clean(d1, clx);
				}
				clx = ds2.rcb[iu] - cx;
				if (clx.isNotEmpty()) {
					cout << "clean d2" << endl;
					cleandone = 1;
					Clean(d2, clx);
				}
			}
			if (uc2.Count96() < 2) break;
		}
	}
	if (cleandone) {
		cout << "cleandone on cells loop" << endl;
		return 1;
	}
	return  0;
}
int SOLVE::SolveUnits3h() {
	uint32_t cleandone = 0;
	for (int iu = 0; iu < 27; iu++) {
		cout << "try iu =" << iu + 1 << endl;
		uint32_t bitiu = 1 << iu;
		BF128 uc = sv81w.unsolved_cells & units3xBM[iu];

		for (int ifl = 0; ifl < 84; ifl++) {
			int fl = floors_3d[ifl];
			const char* myv = t512v[fl];
			int d1 = myv[0] - '1', d2 = myv[1] - '1', d3 = myv[2] - '1';
			DSETS& ds1 = solve.sets.ds[d1], & ds2 = solve.sets.ds[d2],
				ds3 = solve.sets.ds[d3];
			uint32_t uds1 = ds1.d234m.bf.u32[0],
				uds2 = ds2.d234m.bf.u32[0], udsc = uds1 & uds2;
			if (!(udsc & bitiu))	continue;// must be both pair in unit
			BF128 sd1 = ds1.rcb[iu], sd2 = ds2.rcb[iu];
			if (sd1 != sd2) continue;// not same cells
			cout << iu + 1 << " " << d1 + 1 << " " << d2 + 1 << " go clean" << endl;

			int c1 = sd1.getFirstCell(), c2 = sd1.getLastCell();
			int v1 = solve.sv81w.cells[c1] & ~fl,
				v2 = solve.sv81w.cells[c2] & ~fl;
			if (v1) {
				cout << "clean c1 " << c1 << endl;
				cleandone = 1;
				CleanCell(c1, v1);
			}
			if (v2) {
				cout << "clean c2 " << c2 << endl;
				cleandone = 1;
				CleanCell(c2, v2);
			}
		}
	}
	if (cleandone) {
		cout << "cleandone on hidden pairs loop" << endl;
		return 1;
	}
	return  0;
}
//______________ solve any to clear in one floor
int SOLVE::SolveF1(int opt,int modeserate) {// Solve one floor in SLG
	if (modeserate > 1) opp |= 4;
	if (opp & 4) cout << "entry solve f1" << endl;
	int iret = 0;
	SLG slg; slg.InitFromSolve();
	for (int idig = 0; idig < 9; idig++) {
		// mini 3 rows unassigned to have an actif xwing
		if (_popcnt32(sv81w.s_uns[0].bf.u32[idig] & 0777) > 6)continue;
		slg.lfield[0] = sv81w.dm[idig] & sv81w.unsolved_cells;
		slg.ntsd = 0;		slg.dig1 = idig;
		for (int isize = 2; isize < 9; isize++) {
			register uint32_t ux =sv81w.s_uns[isize].bf.u32[idig]&0777,
				iu,bit;
			if (!ux) continue;
			for (iu = 0,bit=1; iu < 9; iu++,bit<<=1) 
				if (ux & bit) 
					slg.tsd[slg.ntsd++] = sv81w.dm[idig]&units3xBM[iu];			
		}
		int more= slg.Expand1_sd_ld(opt,modeserate);// row col if 1
		if (!more) continue;
		if (more == 2) {
			cout <<" no valid fill for digit " << idig + 1 << endl;
			slg.sv.ImageOne(idig, 1);
			sv81w.bug = 1;		return iret;	}
		iret +=1<<idig;
		if (opp & 4 && more) {
			cout << "active  floor digit " << idig + 1 << endl;
			sv81w.ImageOne(idig, 1);
			NameBf128List(" elims seen rc1 0  ", slg.rclean1[idig]);
		}
	}
	memcpy(rclean1, slg.rclean1, 9 * sizeof rclean1[0]);
	return iret;
}
//______________ solve any to clear in one unit
int SOLVE::SolveU1(int modeserate) {// Solve all one unit
	if (opp & 4)
		cout << "entry solve u1" << endl;
	int iret = 0;
	for (int iu = 0; iu < 27; iu++) {// 27 unit
		//cout << "u1 iu " <<iu+1<< endl;
		SLG slg; slg.InitFromSolve();
		BF128 cfield = sv81w.unsolved_cells& units3xBM[iu];
		//NameBf128List("cfield", cfield);
		// store sets by size
		int all_digs = 0;
		for (int ic = 0; ic < 4; ic++) {// sets by size 
			BF128 x= cfield &sets.c2345[ic];
			int cell;
			while ((cell = x.getFirstCell()) >= 0) {
				x.Clear_c(cell);
				slg.tsc[slg.ntsc++]=cell;
				all_digs |= sv81w.cells[cell];
			}
		}
		if (slg.ntsc < 3) continue;
		// add digit links for this unit 
		BF128* wl = slg.lfield;
		memset(wl, 0, sizeof slg.lfield);
		for (int idig = 0; idig < 9; idig++) {
			if (!(all_digs & (1 << idig)))continue;
			wl[idig] |= (cfield & sv81w.dm[idig]);
		}
		// now expand/clean 
		int more = slg.Expand_sc_ld(modeserate);		
		if(more)  iret |= 1<<iu;
	}
	return iret;
}
int SOLVE::SolveU1SC() {// Solve all one unit
	char ws[82]; ws[81] = 0;
	if (opp & 4) cout << "entry solve u1sc" << endl;
	int locdiag = 0;
	int iret = 0;
	for (int iu = 0; iu < 27; iu++) {// 27 unit
		//if (iu == 11)locdiag = 1; else locdiag = 0;
		if(locdiag)cout << "u1 iu " << iu + 1 << endl;
		SLG slg; slg.InitFromSolve();
		BF128 cfield = sv81w.unsolved_cells & units3xBM[iu];
		if (locdiag)cout <<cfield.String3X(ws) <<" unsunit" << endl;		// store sets by size
		int all_digs = 0;
		for (int ic = 0; ic < 4; ic++) {// sets by size 
			BF128 x = cfield & sets.c2345[ic];
			int cell;
			while ((cell = x.getFirstCell()) >= 0) {
				x.Clear_c(cell);
				slg.tsc[slg.ntsc++] = cell;
				all_digs |= sv81w.cells[cell];
			}
		}
		if(locdiag)cout << Char9out(all_digs)
			<<" end sets  " << slg.ntsc << endl;
		if (slg.ntsc < 3) continue;
		// add digit links for this unit 
		BF128* wl = slg.lfield;
		memset(wl, 0, sizeof slg.lfield);
		for (int idig = 0; idig < 9; idig++) {
			if (!(all_digs & (1 << idig)))continue;
			BF128 w = cfield & sv81w.dm[idig];
			wl[idig] |= w;
			if (locdiag)cout <<  w.String3X(ws) << " i="<<idig+1 << endl;
		}
		// now expand/clean 
		int more = slg.Expand_sc_ld(locdiag);
		iret += more;
		if (opp & 4 && more) {
			cout << "active  unit " << iu + 1 << endl;
			//if (sgo.bfx[9] & 8)sv81w.ImageCandidatsShort();
		}
	}
	return iret;
}
//______________ solve any to clear with cells bi values
int SOLVE::IsYbiv(int serate ) {// Solve all cells biv as sets
	//if (opp & 8) 
	//cout << "entry solve ybiv" << endl;
	slgybiv.InitFromSolve();
	memset(slgybiv.lfield, 0, sizeof slgybiv.lfield);
	memset(slgybiv.orf, 0, sizeof slgybiv.orf);
	BF128 dmu[9];
	for (int i = 0; i < 9; i++)dmu[i] = sv81w.dm[i] & sv81w.unsolved_cells;
	// get cellls bi values as sets and link field
	{
		BF128 x = sets.c2345[0];// cells bi values 
		if (x.Count96() < 3) return 0;
		int cell;
		while ((cell = x.getFirstCell()) >= 0) {
			x.Clear_c(cell);
			slgybiv.tsc[slgybiv.ntsc++] = cell;
			// take as link field all seen candidates
			int digs = sv81w.cells[cell],d1,d2;
			bitscanforward(d1, digs);
			bitscanreverse(d2, digs);
			{
				BF128& w = slgybiv.lfield[d1];
				w.Set_c(cell);	w |= dmu[d1] &cell_z3x[cell];
			}
			{
				BF128& w = slgybiv.lfield[d2];
				w.Set_c(cell);	w |=dmu[d2] & cell_z3x[cell];
			}
		}
	}
	//slgybiv.Status(1);
	int ir= slgybiv.Expand_sc_ld(serate); 
	//if (ir&&serate)slgybiv.DumpElims();
	return  ir;
}

//______________ solve   all xy chains/loops
int SOLVE::IsAllBiv(int serate) {// Solve all xy chains
	// cout << "entry solve all biv "<<serate << endl;
	return slgxybiv.AllBiValues(serate);
}
// ________________int SolveUR()___ ur ul via 2  cells biv as base 
struct WUR {
	SOLV81 svr, svf;
	BF128 x,x2d,x2dbs,my2d,my2dbs;
	int digs,d1, d2,cell, c1, c2, c3, c4;
	struct ED {
		int dig; BF128 c;
	}ted[20];	
	void CleanCell(int cell, int digs) {
		svf.cells[cell] &= ~digs;
		svf.dm[d1].Clear_c(cell);
		svf.dm[d2].Clear_c(cell);
	}	

}wur;
int SOLVE::SolveUR() {// select first all 2 digits cells bivalues
	//cout << "entry solveUR " << endl;
	wur.svr= sv81w; wur.svf = sv81w;
	wur.x = sets.c2345[0];// cells bi values
	while (wur.x.Count96() > 1) {
		wur.cell = wur.x.getFirstCell();
		wur.digs = wur.svr.cells[wur.cell];
		bitscanforward(wur.d1, wur.digs);
		bitscanreverse(wur.d2, wur.digs);
		//cout << " try cell " << wur.cell + 1 << " "<<wur.d1+1 << " " << wur.d2 + 1 << endl;
		wur.x2d = (wur.svr.dm[wur.d1] & wur.svr.dm[wur.d2])
			& wur.svr.unsolved_cells;
		wur.my2d = wur.x2d & wur.x;
		wur.x.Clear_c(wur.cell);
		if (wur.my2d.Count96() < 2) continue;
		SolveUR_b();
	}
	int aig = 0;
	for(int i=0;i<9;i++)if(wur.svr.dm[i]!= wur.svf.dm[i])
	{	aig = 1; break;	}
	if (aig) {	sv81w = wur.svf; return 1;	}	
	return 0; }
int SOLVE::SolveUL() {// select first all 2 digits cells bivalues
	//cout << "entry solveUL " << endl;
	wur.svr = sv81w; wur.svf = sv81w;
	wur.x = sets.c2345[0];// cells bi values
	while (wur.x.Count96() > 4) { // min 6 cells max 2 with extra digits
		wur.cell = wur.x.getFirstCell();
		wur.digs = wur.svr.cells[wur.cell];
		bitscanforward(wur.d1, wur.digs);
		bitscanreverse(wur.d2, wur.digs);
		//cout << " try cell " << wur.cell + 1 << " " << wur.d1 + 1 << " " << wur.d2 + 1 << endl;
		wur.x2d = (wur.svr.dm[wur.d1] & wur.svr.dm[wur.d2])
			& wur.svr.unsolved_cells;
		wur.my2d = wur.x2d & wur.x;// all bi values for this pair
		if (wur.my2d.Count96() < 5) {// no UL here kill and loop
			wur.x -= wur.my2d;		continue;	}
		// must have one row on one col 2 digits in box as start
		BF128 wu;
		int aig = 0,cell1,cell2,iunit;
		for (iunit = 0; iunit < 18; iunit++) {
			wu = units3xBM[iunit];		wu &= wur.my2d;
			if (wu.Count96() != 2) continue;
			cell1 = wu.getFirstCell(); cell2 = wu.getLastCell();
			//must be same box 
			if (C_box[cell1] != C_box[cell2]) continue;
			else { wur.x -=wu; aig = 1; break;		}
		}
		if (!aig) {// no start, kill and loop
			wur.x -= wur.my2d;		continue;	}
		 {// we have a start expand in rows 2 ends
			int usedunits = 1 << iunit, rc = iunit / 9,nbox[9];
			memset(nbox, 0, sizeof nbox); // check parity cells hits
			// wu is the start of used bi values expand now both ends
			int mycell = cell1, myrc = rc,nextunit;
			while (1) {//expand first
				nextunit = (myrc) ? mycell/ 9 : (mycell % 9) + 9; 
				int bit = 1 << nextunit;
				if (bit & usedunits) { cout << "loop" << endl; return 0; }// bug
				usedunits |= bit;
				BF128 wu2= units3xBM[nextunit];		wu2 &= wur.my2d;
				if (wu2.Count96() != 2) break;// end of branch	
				wur.x -=wu2;
				wu2.Clear_c(mycell);
				mycell = wu2.getFirstCell();
				nbox[C_box[mycell]]++;
				myrc = 1 - myrc;
			}
			//cout << "end branch 1 cell " << mycell + 1 << "  rc " << myrc << endl; 
			int mycell2 = cell2, myrc2 = rc, nextunit2;
			while (1) {//expand first
				nextunit2 = (myrc2) ? mycell2 / 9 : (mycell2 % 9) + 9;
				int bit = 1 << nextunit2;
				if (bit & usedunits) { cout << "loop" << endl; return 0; }// bug
				usedunits |= bit;
				BF128 wu2 = units3xBM[nextunit2];		wu2 &= wur.my2d;
				if (wu2.Count96() != 2)break; // end of branch				
				wur.x -= wu2;
				wu2.Clear_c(mycell2);
				mycell2 = wu2.getFirstCell();
				nbox[C_box[mycell2]]++;
				myrc2 = 1 - myrc2;
			}
			//cout << "end branch 2 cell " << mycell2 + 1 << "  rc " << myrc2 << endl;
			if (myrc != myrc2) {// should be one cell
				int cell4,pbox=1;
				if (myrc) 	cell4 = 9 * (mycell / 9) + mycell2 % 9;
				else cell4 = 9 * (mycell2 / 9) + mycell % 9;
				//cout << " ul 1 cell " << cell4 + 1 << endl;
				// must be boxes pair after cell4
				nbox[C_box[cell4]]++;
				for (int i = 0; i < 9; i++)if (nbox[i] & 1) { pbox = 0; break; }
				if (pbox) {
					//cout << "url active 1" << endl;
					wur.CleanCell(cell4, wur.digs);
				}
				continue;
			}
			//  now can be 2 cells in row or col
			if (myrc) {// next is row both end
				BF128 wxr = units3xBM[nextunit]; wxr |= units3xBM[nextunit2];
				wxr&= wur.x2d;
				// if all boxes pair, look in band 
				int nodd = 0;
				for (int i = 0; i < 9; i++)if (nbox[i] & 1) nodd++;
				if (nodd > 2 || nodd == 1)continue; // not the pattern
				if (nodd==2) {// must be 2 box in stack
					int ibx[2], n = 0;
					for (int i = 0; i < 9; i++)if (nbox[i] & 1) ibx[n++]=i;
					if (ibx[0]%3 == ibx[1]%3) {//must be to have one col
						BF128 wx = units3xBM[ibx[0]];
						wx |= units3xBM[ibx[1]];	wx &=wxr; 						
						if (wx.Count96() == 2) {// only one column can fit
							//cout << "this is a column 2 cells" << endl;
						}
					}
				}
				else { //must be same band one col free box
					int band1 = (mycell / 9) / 3, band2 = (mycell2 / 9) / 3;
					if (band1 == band2) {
						int stack1 = (mycell % 9) / 3, stack2 = (mycell2 % 9) / 3;
						for (int ist = 0; ist < 3; ist++) {
							if (ist == stack1 || ist == stack2) continue;
							int col0 = 3 * ist + 9;
							for (int icol = 0; icol < 3; icol++) {
								int col = col0 + icol;
								BF128 wrc=wxr& units3xBM[col];
								if (wrc.Count96() == 2) { 
									//cout << "this is a column 2 cells" << endl;
								}
							}
						}
					}
				}
			}
			else {// next is col both end 
				BF128 wxc = units3xBM[nextunit]; wxc |= units3xBM[nextunit2];
				wxc&= wur.x2d;
				// if all boxes pair, look in stack
				int nodd = 0;
				for (int i = 0; i < 9; i++)if (nbox[i] & 1) nodd++;
				if (nodd > 2 || nodd == 1)continue; // not the pattern
				if (nodd == 2) {// must be 2 box in band
					int ibx[2], n = 0;
					for (int i = 0; i < 9; i++)if (nbox[i] & 1) ibx[n++] = i;
					if (ibx[0] % 3 == ibx[1] % 3) {//must be to have one col
						BF128 wx = units3xBM[ibx[0]];
						wx |= units3xBM[ibx[1]];	wx &= wxc;
						if (wx.Count96() == 2) {// only one column can fit
							//cout << "this is a row 2 cells" << endl;
						}
					}
				}
				else { //must be same stack one row free box
					int stack1 = (mycell % 9) / 3, stack2 = (mycell2 % 9) / 3;
					if (stack1 == stack2) {
						int band1 = (mycell / 9) / 3, band2 = (mycell2 / 9) / 3;
						for (int ib = 0; ib < 3; ib++) {
							if (ib == band1 || ib == band2) continue;
							int row0 = 3 * ib;
							for (int irow = 0; irow < 3; irow++) {
								int row = row0 + irow;
								BF128 wcr = wxc & units3xBM[row];
								if (wcr.Count96() == 2) {
									//cout << "this is a row 2 cells" << endl;
								}
							}
						}
					}
				}

			}
		}
	}
	int aig = 0;
	for (int i = 0; i < 9; i++)if (wur.svr.dm[i] != wur.svf.dm[i])
	{
		aig = 1; break;
	}
	if (aig) { sv81w = wur.svf; return 1; }
	return 0;
}

void SOLVE::SolveUR_b() {//  base row or col
	//cout << "entry UR_b  cell "<< wur.cell+1 << endl;
	BF128 y = wur.my2d;// cell bi values 
	sv81w = wur.svr; // toujours partir de initial;
	int cell1 = wur.cell, row = cell1 / 9, col = cell1 % 9,
		band1 = row / 3, stack1 = col / 3;
	y.Clear_c(cell1);
	BF128 yr = y & units3xBM[row], yc = y & units3xBM[col + 9];
	BF128 yrc = yr | yc;
	//cout << "yrc count = " << yrc.Count96() <<" " << yr.Count96() << " " << yc.Count96() << endl;
	if (yrc.isEmpty()) return;;// not a base 2 in row or 2 in col
	wur.x -= yrc;// clear all cells of this potential UR UL as start
	if (yrc.Count96() == 2) {//type 1 UR if  
		int cell2 = yr.getFirstCell(), cell3 = yc.getFirstCell();
		int row2 = cell3 / 9, col2 = cell2 % 9, cell4 = 9 * row2 + col2;
		if ((band1 != row2 / 3) && (stack1 != col2 % 3))return; // not UR 
		if (wur.x2d.Off_c(cell4)) return; // not a UR  
		//wur.AddCleanCell(cell4, wur.digs,45);
		//cout << "ur1 direct " << wur.cell + 1 << " " << cell4 + 1 << endl;
		return;
	}
	// now a start base 2 r/c
	if (yr.isNotEmpty()) {// row base search col 
		//cout << "row base search" << endl;
		int cell2 = yr.getFirstCell(), col2 = cell2 % 9,
			stack2 = col2 / 3, ra = 0, rb = 9;
		BF128 w = units3xBM[col + 9]; w |= units3xBM[col2 + 9];
		wur.x2dbs = wur.x2d & w;
		if (stack1 != stack2) {//search in band only
			ra = 3 * band1; rb = ra + 3;
		}
		for (int r = ra; r < rb; r++)if (r != row) {
			BF128 wr = wur.x2dbs & units3xBM[r], wrb = wr & wur.my2d;
			if (wr.Count96() == 2) {// one elem or UR1 to see
				int cell3 = wr.getFirstCell(), cell4 = wr.getLastCell();
				//cout << "ur  seen rbase  " << wur.cell + 1 << endl;
				if (wrb.isNotEmpty()) {// UR1
					wur.x.Clear_c(cell4); SolveUR4(cell2, cell4, cell1, cell3);
					//cout << " turn to ur1" << endl;
					continue;
				}
				continue;
			}
		}
	}
	else { // column base search rows 
		int cell2 = yc.getFirstCell(),	row2 = cell2 / 9,
			band2=row2/3,ca=0,cb=9;
		//cout << "col base search cell2="<<cell2+1 << endl;
		BF128 w = units3xBM[row]; w |= units3xBM[row2];
		wur.x2dbs = wur.x2d & w;
		if (band1 != band2) {//search in band only
			ca = 3 * stack1; cb = ca + 3;
		}
		//cout << "search cols " << ca+1 << " " << cb+1 << endl;
		for (int c = ca; c < cb ; c++)if (c != col) {
			BF128 wc = wur.x2dbs & units3xBM[c + 9], wcb = wc & wur.my2d;
			if (wc.Count96() == 2) {// one elem to see
				int cell3 = wc.getFirstCell(), cell4 = wc.getLastCell();
				//cout << "ur seen cbase  " << wur.cell + 1 << endl;
				if (wcb.isNotEmpty()) {//UR1
					wur.x.Clear_c(cell4); SolveUR4(cell2, cell4, cell1, cell3);
					//cout << " turn to ur1" << endl;
					continue;
				}
				continue;
			}
		}
	}
}
void SOLVE::SolveUR4(int c1, int c2, int c3, int c4) {	// c1 c2 c3 c4 2/3 biv
	// c3 pair UR1
	// c3c4 el (2) dig biv or     hidden/naked xx
	if (sets.c2345[0].On_c(c3)) {//  bi values this is UR1
		//cout << "ur1 to clean cell " << c4 + 1 << endl;
		wur.CleanCell(c4, wur.digs);
		return;
	}
	int rowa = c3 / 9, cola = c3 % 9, boxa=3*(rowa/3)+cola/3;
	int rowb = c4 / 9, colb = c4 % 9, boxb = 3 * (rowb / 3) + colb / 3;

	BF128 wab; wab.SetAll_0();
	if (rowa == rowb)wab |= units3xBM[rowa];
	if (cola == colb)wab |= units3xBM[cola+9];
	if (boxa == boxb)wab |= units3xBM[boxa+18];
	SLG slg; slg.InitFromSolve();
	// now kill cell c4 and c3 dummy no digit pair 
	slg.sv.cells[c3] |= slg.sv.cells[c4];// all digits
	slg.sv.cells[c3] &= ~wur.digs; // kill 2 digits 
	wab.Clear_c(c4);
	wab &= sv81w.unsolved_cells;
	BF128 x = wab;
	int cell;
	while ((cell = x.getFirstCell()) >= 0) {
		x.Clear_c(cell);
		slg.tsc[slg.ntsc++] = cell;
	}
	// build linkfield all unit(s) less biv in c3 c4
	//memset(slg.lfield, 0, sizeof slg.lfield);
	memset(slg.orf, 0, sizeof slg.orf);
	for (int idig = 0; idig < 9; idig++) {
		BF128 w = slg.sv.dm[idig] & wab;
		if (idig == wur.d1 || idig == wur.d2)w.Clear_c(c3);
		slg.lfield[idig] = w;
	}
	int more = slg.Expand_sc_ld();// now expand/clean
	/*
		if (opp & 4 && more) 
			cout << "active  unit " << iu << endl;
	*/
}

//______________ solve band/stack cells as set
int SOLVE::IsBandStack() {// Solve all cells  as sets
	if (opp & 8) cout << "entry solve band/stack" << endl;
	int iret = 0; 
	for (int ibs = 0; ibs < 6; ibs++) {
		SLG slg; slg.InitFromSolve();
		memset(slg.orf, 0, sizeof slg.orf);
		BF128 cfield = sv81w.unsolved_cells & band3xBM[ibs];
		// store sets by size
		for (int ic = 0; ic < 4; ic++) {// sets by size 
			BF128 x = cfield & sets.c2345[ic];
			int cell;
			while ((cell = x.getFirstCell()) >= 0) {
				x.Clear_c(cell);
				slg.tsc[slg.ntsc++] = cell;
			}
		}
		// link field per digit
		for (int i = 0; i < 9; i++)
			slg.lfield[i] = sv81w.dm[i] & cfield;
		int more = slg.Expand_sc_ld();
		iret += more;
		if (opp & 8 && more) {
			cout << "active band/stack " << ibs << endl;			
		}
	}
	return iret;
}
int SOLVE::IsBandStack23(int serate ) {// Solve all cells2/3v as sets
	if (opp & 8) cout << "entry solve band/stack 23" << endl;
	int iret = 0;
	for (int ibs = 0; ibs < 6; ibs++) {
		SLG slg; slg.InitFromSolve();
		memset(slg.orf, 0, sizeof slg.orf);
		BF128 cfield = sv81w.unsolved_cells & band3xBM[ibs];
		// store sets pairs triplets  by size
		for (int ic = 0; ic < 2; ic++) {// sets by size 
			BF128 x = cfield & sets.c2345[ic];
			int cell;
			while ((cell = x.getFirstCell()) >= 0) {
				x.Clear_c(cell);
				slg.tsc[slg.ntsc++] = cell;
			}
		}
		if (slg.ntsc < 3) return 0;
		// link field per digit
		for (int i = 0; i < 9; i++)
			slg.lfield[i] = sv81w.dm[i] & cfield;
		int more = slg.Expand_sc_ld(serate);
		if (more)iret |= 1 << ibs;
		if (opp & 8 && more) {
			cout << "active band/stack " << ibs << endl;
		}
	}
	return iret;
}
#ifdef DESKON
void SOLVE::SolveQuick(char* ze) {
	if (Init(ze))return;
	cout<<ze << " sol solvequick" << endl;
	if( (opp & 3)==2) {
		for (int i = 0; i < 81; i++) cout << solve.g0[i] + 1;
		sv81w.ImageCandidats(1);  
	}
	step = 0;
	while (++step <30 && sv81w.unsolved_cells.isNotEmpty()) {
		if (opp & 1)cout << "start cycle cpt=" << step << endl;
		if(step>1 && (opp&1))sv81w.ImageCandidats(1);
		int loop = 0,map=0;
		if (!solve.SinglesAtStart()) {
			if (sv81w.unsolved_cells.isEmpty()) {
				cout << "solved" << endl;
				return;
			}
			if (opp&1) {
				cout << "pm after singles" << endl;
				sv81w.ImageCandidats(1);
			}
		}
		//================ locked in mini rows cols box
		if (SolveMinis()) {
			if (opp & 1)cout << " solve  minis active " << endl;
			continue;
		}
		SetsBuild();
		//______________ units
		if (SolveU1()) {
			if (opp & 1)cout << " solve  unit active " << endl;
			continue;
		}		
		//______________ one floor
		if (SolveF1()) {
			if (opp & 1)cout << " solve one floor active " << endl;
			continue;
		}
		
		if (sgo.vx[7] & 1) {//______________ URs
			if (SolveUR()) {
				if (opp & 1)cout << " solve ur active " << endl;
				continue;
			}
			if (SolveUL()) {
				if (opp & 1)cout << " solve ur active " << endl;
				continue;
			}
		}

		//______________ cells bi values (Ybis)
		if (IsYbiv()) {
			if (opp & 1)cout << " solve y biv active " << endl;
			continue;
		}
		
		//______________ Band/Stack elims
		if (IsBandStack23()) {
			if (opp & 1)cout << " band/stack  active " << endl;
			continue;
		}
		
		//______________ xy chains  elims
		if (IsAllBiv()) {
			if (opp & 1)cout << " xy chains  active " << endl;
			continue;
		}


		{
			cout << " not solved final " << endl;
			sv81w.Dump();
			for (int i = 0; i < 81; i++)
				if (sv81w.unsolved_cells.Off_c(i))
					cout << g0[i] + 1;
				else cout << '.';
			cout << endl;
			for (int i = 0; i < 81; i++)
				if (sv81w.unsolved_cells.Off_c(i))
					fout1 << g0[i] + 1;
				else fout1 << '.';
			fout1<<';'<<81- sv81w.unsolved_cells.Count96() << endl;

			char ws[82]; ws[81] = 0;
			cout << sv81w.unsolved_cells.String3X(ws) << endl;
		}

		return;
	}
	
}
void SOLVE::SolveExpandSolverBase(char* ze) {
	if (Init(ze))return;;
	if (opp & 1) {
		cout << ze << " sol solvexpand" << endl;
		for (int i = 0; i < 81; i++) cout << solve.g0[i] + 1;
		sv81w.ImageCandidats(1);
	}
	step = 0;
	while (++step < 30 && sv81w.unsolved_cells.isNotEmpty()) {
		if (opp & 1)cout << "start cycle cpt=" << step << endl;
		if (step > 1 && (opp & 1))sv81w.ImageCandidats(1);
		int loop = 0, map = 0;
		if (!solve.SinglesAtStart()) {
			if (sv81w.unsolved_cells.isEmpty()) {
				if (opp & 1)cout << "solved" << endl;
				return;
			}
			if (opp & 1) {
				cout << "pm after singles" << endl;
				sv81w.ImageCandidats(1);
			}
		}
		//================ locked in mini rows cols box
		if (SolveMinis()) {
			if (opp & 1)cout << " solve  minis active " << endl;
			continue;
		}
		SetsBuild();
		//______________ units
		if (SolveU1()) {
			if (opp & 1)cout << " solve  unit active " << endl;
			continue;
		}
		//______________ one floor
		if (SolveF1(1)) {
			if (opp & 1)cout << " solve Xwing... " << endl;
			continue;
		}

		if (sgo.vx[7] & 1) {//______________ URs
			if (SolveUR()) {
				if (opp & 1)cout << " solve ur active " << endl;
				continue;
			}
			if (SolveUL()) {
				if (opp & 1)cout << " solve ur active " << endl;
				continue;
			}
		}

		//______________ cells bi values (Ybis)
		if (0 &&IsYbiv()) {
			if (opp & 1)cout << " solve y biv active " << endl;
			continue;
		}

		//______________ Band/Stack elims
		if (0 &&IsBandStack23()) {
			if (opp & 1)cout << " band/stack  active " << endl;
			continue;
		}

		//______________ xy chains  elims
		if (0 &&IsAllBiv()) {
			if (opp & 1)cout << " xy chains  active " << endl;
			continue;
		}


		{
			if (opp & 1)cout << " not solved final " << endl;
			
			for (int i = 0; i < 81; i++)
				if (sv81w.unsolved_cells.Off_c(i))
					fout1 << g0[i] + 1;
				else fout1 << '.';
			fout1 << ';' << 81 - sv81w.unsolved_cells.Count96() << endl;
			//char ws[82]; ws[81] = 0;
			//cout << sv81w.unsolved_cells.String3X(ws) << endl;
		}
		return;
	}


}

//int SolveIsEasy char* ze,int nuns=25);
int SOLVE::SolveIsEasy(char* ze,int nuns) {
	if (Init(ze))return -1;
	step = 0;
	while (++step < 30 ) {
		int nu = sv81w.unsolved_cells.Count96();
		if (!nu) return 0;
		if (nu <= nuns) return -1;
		int loop = 0, map = 0;
		svr = sv81w;
		if (!solve.SinglesAtStart()) {
			if (sv81w.unsolved_cells.isEmpty()) {
				//cout << "solved" << endl;
				return 0;
			}
			if (0) {
				cout << "pm after singles" << endl;
				sv81w.ImageCandidats(1);
			}
		}

		//================ locked in mini rows cols box
		if (SolveMinis()) continue;		
		SetsBuild();
		//______________ units
		if (SolveU1()) continue;
		
		//______________ one floor
		if (SolveF1(1)) continue;
		if (SolveUR()) continue;
		if (SolveUL()) continue;
		//sv81w.ImageCandidats(1);
		return 1;
	}
	return 1;
}
int SOLVE::SolveIsVeryEasy(char* ze ) {
	//cout << "solve very easy" << endl;
	if (Init(ze))return -1;
	//cout << "svego" << endl;
	//sv81w.ImageCandidats(1);	
	step = 0;
	while (++step < 30) {
		int nu = sv81w.unsolved_cells.Count96();
		if (!nu) return 0;
		int loop = 0, map = 0;
		svr = sv81w;
		if (!solve.SinglesAtStart()) {
			if (sv81w.unsolved_cells.isEmpty()) {
				//cout << "solved" << endl;
				return 0;
			}
			if(0){
				cout << "pm after singles" << endl;
				sv81w.ImageCandidats(1);
			}
		}

		//================ locked in mini rows cols box
		if (SolveMinis()) continue;
		SetsBuild();
		//______________ units
		if (SolveU1()) continue;

		//______________ one floor
		//if (SolveF1(1)) continue;
		if (SolveUR()) continue;
		if (SolveUL()) continue;
		//sv81w.ImageCandidats(1);
		return 1;
	}
	return 1;
}
int SOLVE::SolveIsHard(char* ze) {
	if (Init(ze))return -1;
	step = 0;
	while (++step < 30) {
		int nu = sv81w.unsolved_cells.Count96();
		if (!nu) return 0;
		int loop = 0, map = 0;
		svr = sv81w;
		if (!solve.SinglesAtStart()) {
			if (sv81w.unsolved_cells.isEmpty()) return 0;			
		}

		//================ locked in mini rows cols box
		if (SolveMinis()) continue;
		SetsBuild();
		//______________ units
		if (SolveU1()) continue;

		//______________ one floor
		if (SolveF1(1)) continue;
		if (SolveUR()) continue;
		if (SolveUL()) continue;
		//______________ cells bi values (Ybis)
		if (IsYbiv()) continue;
		if (IsBandStack23())continue;
		if (IsAllBiv()) continue;		
		//sv81w.ImageCandidats(1);
		return 1;
	}
	return 1;
}


void SOLVE::SolveExpandTestMultiFloors(char* ze) {
	// catch and check floors
	int ll = (int)strlen(ze), fl = 0;
	cout << " ll=" << ll << "  " << &ze[82] << endl;
	// kill blanks end of line if any

	for (int i = 82; i < ll; i++) {
		int d = ze[i] - '1';
		if (d < 0 || d>8) return; // not valid
		int bit = 1 << d;
		if (fl & bit) return;// duplicate
		fl |= bit;
	}
	if (_popcnt32(fl) > 5) return; // not searched here 
	int fln = 0x1ff ^ fl;
	for (int i=0;i<9;i++) if(fln&(1<<i)){// first bit
		fln = 1 << i; break;	}// is dummy 
	
		
		if (Init(ze))return;
	if (1) {
		//cout << ze << " sol solvexpand" << endl;
		for (int i = 0; i < 81; i++) cout << solve.g0[i] + 1;
		cout << endl;
		sv81w.ImageCandidats(1);
	}
	cout << Char9out(fl) << " go for digits" << endl;
	//return;

	step = 0;
	while (++step < 30 && sv81w.unsolved_cells.isNotEmpty()) {
		if (opp & 1)cout << "start cycle cpt=" << step << endl;
		if (step > 1 && (opp & 1))sv81w.ImageCandidats(1);
		int loop = 0, map = 0;
		svr = sv81w;
		if (!solve.SinglesAtStart()) {
			if (sv81w.unsolved_cells.isEmpty()) {
				if (opp & 1)cout << "solved" << endl;
				return;
			}
			if (opp & 1) {
				cout << "pm after singles" << endl;
				sv81w.ImageCandidats(1);
			}
		}
		//================ locked in mini rows cols box
		if (SolveMinis()) {
			if (opp & 1)cout << " solve  minis active " << endl;
			continue;
		}
		SetsBuild();
		//______________ units
		if (SolveU1()) {
			if (opp & 1)cout << " solve  unit active " << endl;
			continue;
		}
		//______________ one floor
		if (SolveF1(1)) {
			if (opp & 1)cout << " solve Xwing... " << endl;
			continue;
		}

		if (sgo.vx[7] & 1) {//______________ URs
			if (SolveUR()) {
				if (opp & 1)cout << " solve ur active " << endl;
				continue;
			}
			if (SolveUL()) {
				if (opp & 1)cout << " solve ur active " << endl;
				continue;
			}
		}

		//______________ cells bi values (Ybis)
		if (0 && IsYbiv()) {
			if (opp & 1)cout << " solve y biv active " << endl;
			continue;
		}

		//______________ Band/Stack elims
		if (0 && IsBandStack23()) {
			if (opp & 1)cout << " band/stack  active " << endl;
			continue;
		}

		//______________ xy chains  elims
		if (0 && IsAllBiv()) {
			if (opp & 1)cout << " xy chains  active " << endl;
			continue;
		}
		//=================== Enter the multi floors test

		{
			cout << " not solved final try multifloors " << endl;
			sv81w.ImageCandidatsShort();
			sv81w.ImageMulti(fl, fln, 0);
			//for (int i = 0; i < 9; i++) //if (fl & ((1 << i)))
			//	 sv81w.ImageOne(i, 0);
		}
		// find mullti floors cells and link digits
		mif.Go(fl);

		return;
	}


}

void SOLVE::FilterTridagon(char* ze) {
	if (Init(ze))return;;
	//cout << " FilterTridagon" << endl;
	if ((opp & 3) == 2) {
		for (int i = 0; i < 81; i++) cout << solve.g0[i] + 1;
		sv81w.ImageCandidats(1);
	}
	step = 0;
	while (++step < 20 && sv81w.unsolved_cells.isNotEmpty()) {
		svr = sv81w;
		solve.SinglesAtStart();
		if (sv81w.unsolved_cells.Count96() <50 ) return;
		// assumed no interest if >=32 given
		
		//================ locked in mini rows cols box
		if (SolveMinis()) continue;
		SetsBuild();
		if (SolveU1()) continue;
		if (SolveF1()) continue;
		if (IsYbiv()) continue;
		if (IsBandStack23()) continue;
		//if (IsAllBiv()) continue;

		{// keep it for later
			for (int i = 0; i < 81; i++)
				if (sv81w.unsolved_cells.Off_c(i))
					fout1 << g0[i] + 1;
				else fout1 << '.';
			fout1 << ';' << 81 - sv81w.unsolved_cells.Count96() << endl;
		}
		return;
	}

}
void SOLVE::FilterColoin(char* ze) {
	if (Init(ze))return;;
	//cout << " FilterTridagon" << endl;
	if ((opp & 3) == 2) {
		for (int i = 0; i < 81; i++) cout << solve.g0[i] + 1;
		sv81w.ImageCandidats(1);
	}
	step = 0;
	while (++step < 30 && sv81w.unsolved_cells.isNotEmpty()) {
		svr = sv81w;
		solve.SinglesAtStart();
		//================ locked in mini rows cols box
		if (SolveMinis()) continue;
		SetsBuild();
		if (SolveU1()) continue;
		if (SolveF1()) continue;
		if (IsYbiv()) continue;
		if (IsBandStack23()) continue;
		//if (IsAllBiv()) continue;
		if (IsTE1() > 1) continue;
		{// keep it for later
			for (int i = 0; i < 81; i++)
				if (sv81w.unsolved_cells.Off_c(i))
					fout1 << g0[i] + 1;
				else fout1 << '.';
			fout1 << ';' << 81 - sv81w.unsolved_cells.Count96() << endl;
		}
		return;
	}

}
void SOLVE::FindDigitsBoxes(char* ze) {
	if (CommonToMore(ze))return;

	int digstosee = 0;
	BF128 uns = sv81w.unsolved_cells;

	//===== new code 3 digits <2known one box
	int boxes = 0, box=0, box2=-1,nbox[9],nclues=0;
	memset(nbox, 0, sizeof nbox);
	for (int i = 0; i < 9; i++) {
		BF128 w = sv81w.dm[i] - uns;
		int nn = w.Count96(),c;
		if (nn < 2) {
			digstosee |= 1 << i;
			if (nn) {
				c = w.getFirstCell();
				int b = C_box[c];
				boxes |= 1 <<b;
				nbox[b]++;
			}
		}

	}
	int ndigs = _popcnt32(digstosee);
	fout1 << ze << ";";

	// out fix length ;a;b;dddd  a box base b second box 

	if (ndigs < 3) { // recheck for one with 2 given 
		if (ndigs<2 ||_popcnt32(boxes) > 1) { 
			fout1 << "0;0;----" << endl; return; }
		int nmore = 0;
		for (int i = 0; i < 9; i++) {
			BF128 w = sv81w.dm[i] - uns;
			int nn = w.Count96(), c;
			if (nn ==2) {// only one 
				if(nmore) { 
					fout1 << "0;0,  --" << endl; return; }
				digstosee |= 1 << i;
				nmore++; ndigs++;
				c = w.getFirstCell();
				nbox[C_box[c]]++;
				c = w.getLastCell();
				nbox[C_box[c]]++;
			}
		}
		if (ndigs < 3) { fout1 << "0;0; ---" << endl; return; }
	}

	if (_popcnt32(boxes) > 2) { fout1 << "0;0;" ;  }
	else {
		for (int i = 0; i < 9; i++) if (nbox[i])
			if (nbox[i] > 1) box = i; else box2 = i;
		fout1  << box + 1 << ";" << box2 + 1 << ";";
	}
	// digits as last field
	int nx = _popcnt32(digstosee);
	if (nx == 3) fout1 <<" ";
	for (int i = 0; i < 9; i++) if (digstosee & (1 << i)) fout1 << i + 1;
	fout1 << endl;
	return;

}
int  SOLVE::CommonToMore(char* ze,int lim) {
	int locopp = 0;// opp pour tests
	if (Init(ze))return 1;
	if (locopp & 1) {
		for (int i = 0; i < 81; i++) cout << solve.g0[i] + 1;
		cout << endl;
	}
	step = 0;
	while (++step < 30 && sv81w.unsolved_cells.isNotEmpty()) {
		if (locopp & 1)cout << "start cycle cpt=" << step << endl;
		if (step > 1 && (opp & 1))sv81w.ImageCandidats(1);
		int loop = 0, map = 0;
		svr = sv81w;
		if (!solve.SinglesAtStart()) {
			if (sv81w.unsolved_cells.isEmpty()) {
				if (opp & 1)cout << "solved" << endl;
				return 1;
			}
			if (locopp & 1) {
				cout << "pm after singles" << endl;
				sv81w.ImageCandidats(1);
			}
		}
		//================ locked in mini rows cols box
		if (SolveMinis()) {
			if (locopp & 1)cout << " solve  minis active " << endl;
			continue;
		}
		if (lim & 1) return 0;
		SetsBuild();
		//______________ units
		if (SolveU1()) {
			if (locopp & 1)cout << " solve  unit active " << endl;
			continue;
		}
		//______________ one floor
		if (SolveF1(1)) {
			if (locopp & 1)cout << " solve Xwing... " << endl;
			continue;
		}

		if (sgo.vx[7] & 1) {//______________ URs
			if (SolveUR()) {
				if (locopp & 1)cout << " solve ur active " << endl;
				continue;
			}
			if (SolveUL()) {
				if (locopp & 1)cout << " solve ur active " << endl;
				continue;
			}
		}
		if (lim & 2) return 0;
		//______________ cells bi values (Ybis)
		if ( IsYbiv()) {
			if (locopp & 1)cout << " solve y biv active " << endl;
			continue;
		}

		//______________ Band/Stack elims
		if ( IsBandStack23()) {
			if (locopp & 1)cout << " band/stack  active " << endl;
			continue;
		}
		if (lim & 4) return 0;

		//______________ xy chains  elims
		if ( IsAllBiv()) {
			if (locopp & 1)cout << " xy chains  active " << endl;
			continue;
		}

		return 0;
	}
	return 0;
}

void SOLVE::SolveExpandMoreAnalysis(char* ze) {
	if (CommonToMore( ze))return;
	int digstosee = 0;
	BF128 uns = sv81w.unsolved_cells;

	//===== new code 3 digits <2known one box
	int boxes = 0, box = 0, box2 = -1, nbox[9];
	memset(nbox, 0, sizeof nbox);
	for (int i = 0; i < 9; i++) {
		BF128 w = sv81w.dm[i] - uns;
		int nn = w.Count96(), c;
		if (nn < 3) {
			digstosee |= 1 << i;
			if (nn) {
				c = w.getFirstCell();
				int b = C_box[c];
				boxes |= 1 << b;
				nbox[b]++;
			}
		}

	}
	int ndigs = _popcnt32(digstosee);	//=================== Enter the multi floors test
	int fln = 0x1ff ^ digstosee;
	for (int i = 0; i < 9; i++) if (fln & (1 << i)) {// first bit
		fln = 1 << i; break;	}// is dummy 
	cout << " not solved final start analysis digs to see "
		<< Char9out(digstosee )<< endl;
	sv81w.ImageCandidats(1);
	for (int i = 0; i < 9; i++) if (digstosee & ((1 << i)))
		sv81w.ImageOne(i);

}
void SOLVE::SolveScenario(char* ze) {
	// init
	{
		sgo.vx[7] = 1;// do URs
		sgo.bfx[9] |= 8;
		solve.opp = 0xff;// all elims??
		cout << ze << " sol solve scenario" << endl;
		memcpy(puz, ze, 81); puz[81] = 0;
		if (!SkbfCheckValidityQuick(puz)) {
			cout << ze << "not valid" << endl;	return;
		}
		for (int i = 0; i < 81; i++) cout << pzhe->gsol[i] + 1;
		cout << " sol " << endl;
		memcpy(g0, pzhe->gsol, sizeof g0);
		sv81w.Init(g0);
		if (sv81w.GoSudoku(puz)) {
			cout << puz << " init failed" << endl;
			return;
		}
		//sv81w.ImageCandidats(1);
		sv81w.ImageCandidatsShort();

	}
	step = 0;// solve easy steps on a valid PM
	while (++step < 3 && sv81w.unsolved_cells.isNotEmpty()) {
		if (sv81w.bug)break;
		cout << "start cycle cpt=" << step << endl;
		if (step > 1)sv81w.ImageCandidatsShort();
		int loop = 0, map = 0;
		svr = sv81w;
		if (!solve.SinglesAtStart()) {
			if (sv81w.unsolved_cells.isEmpty()) {
				cout << "solved" << endl; return;
			}
		}
		if (sv81w.bug)break;
		//================ locked in mini rows cols box
		if (SolveMinis()) continue;
		SetsBuild();
		//______________ units
		if (SolveU1()) continue;
		if (SolveF1(1)) continue;
		if (SolveUR()) continue;
		if (SolveUL()) continue;
		if (IsYbiv()) continue;
		if (IsBandStack23()) 	continue;	
		if ( IsAllBiv()) continue;
		break;
	} 
	{
		sv81w.ImageCandidatsShort();
		for (int i = 0; i < 9; i++)
			sv81w.ImageOne(i);

	}
	// set scenario
	cout << "setup scenario" << endl;
	for (int i = 0; i < 10; i++) {// 9 strings for 9 cells
		char* s = sgo.s_strings[i];
		if (!s) break; // stop at first not given string
		//cout << s << endl;
		int l = (int)strlen(s);
		if (l < 3) return;//not valid
		cout << &s[2] << "r" << s[0] << "c" << s[1] << endl;
		if (s[0] < '1' || s[0] > '9') return;
		if (s[1] < '1' || s[1] > '9') return;
		int vc1 = 0,cell=9*(s[0]-'1')+s[1]-'1';
		for (int i = 2; i < l; i++) {
			char c = s[i];
			if (c < '1' || c > '9') return;
			vc1 |= 1 << (c - '1');
		}
		int vc1f= vc1 & sv81w.cells[cell];// only existing digits
		if (vc1!=vc1f) return;
		int toclean= sv81w.cells[cell] & ~ vc1,dig;
		if(toclean)sv81w.CleanCell(cell, toclean);
		if (_popcnt32(vc1) == 1) {
			bitscanforward(dig, vc1);
			sv81w.Assign(dig, cell);
		}
			
	}
	sv81w.ImageCandidatsShort();
	{
		char ws[82]; ws[81] = 0;
		cout << sv81w.unsolved_cells.String3X(ws) << " uns" << endl;
		for (int i = 0; i < 9; i++)
			sv81w.ImageOne(i);
	}

	step = 0;
	//return;
	while (++step < 30 && sv81w.unsolved_cells.isNotEmpty()) {
		if (sv81w.bug)break;
		cout << "start cycle cpt=" << step << endl;
		//if (step == 5) {// bug analysis 
			//for (int i = 0; i < 9; i++)
			//	sv81w.ImageOne(i);
		//}
		if (step > 1 )sv81w.ImageCandidatsShort();
		sv81w.loop = 0;
		sv81w.DoLastInCell(); if (sv81w.Conflict())break;
		sv81w.DoLastInUnit(); if (sv81w.Conflict())break;
		if (sv81w.loop)sv81w.ImageCandidatsShort();
		if (sv81w.unsolved_cells.isEmpty()) {
				cout << "solved" << endl;return;}
		if (sv81w.Conflict())break;
		//================ locked in mini rows cols box
		if (SolveMinis()) {
			sv81w.ImageCandidatsShort();
			sv81w.loop++; 
		}
		if (sv81w.Conflict())break;
		SetsBuild();

		//______________ units
		if (SolveU1SC()) {
			sv81w.ImageCandidatsShort();
			sv81w.loop++; 
		}
		if (sv81w.Conflict())break;// set print options for eliminations
		//______________ one floor
		if (SolveF1(1)) {
			sv81w.ImageCandidatsShort();
			cout << " end solve one floor  active " << endl;
			sv81w.loop++; 
		}
		if (sv81w.Conflict() || sv81w.bug)break;
		//______________ xy chains  elims
		if  (IsAllBiv()) {
			cout << " xy chains  active " << endl;
			sv81w.loop++;
		}
		if (sv81w.Conflict())break;
		if (sv81w.loop) continue;
		break;
		if (sgo.vx[7] & 1) {//______________ URs
			if (SolveUR()) {
				if (opp & 1)cout << " solve ur active " << endl;
				continue;
			}
			if (SolveUL()) {
				if (opp & 1)cout << " solve ur active " << endl;
				continue;
			}
		}

		//______________ cells bi values (Ybis)
		if (0 && IsYbiv()) {
			if (opp & 1)cout << " solve y biv active " << endl;
			continue;
		}

		//______________ Band/Stack elims
		if (0 && IsBandStack23()) {
			if (opp & 1)cout << " band/stack  active " << endl;
			continue;
		}




	}
	sv81w.ImageCandidatsShort();
}
#endif