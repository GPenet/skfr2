

//========================================= solve status
void  SOLV81::Dump() {
	ImageCandidats(1);
	char ws[82]; ws[81] = 0;
	cout << unsolved_cells.String3X(ws) << " unsolved_cells"  << endl;
	cout << (ccm[0]&unsolved_cells).String3X(ws) << " cells to assign" << endl;

	for (int i = 0; i < 9; i++)
		cout << ccm[i].String3X(ws) << " cm" << i << endl;
	for (int i = 0; i < 9; i++)
		cout << dm[i].String3X(ws) << " dm" << i << endl;
}
int  SOLV81::IsPossibleTridagon() {
	BF128 w = ccm[2];
	char ws[82]; ws[81] = 0;
	cout <<w.String3X(ws) << " triplests cells"  << endl;
	if (w.Count96() < 11) return 0;

	int cpt = 0;
	while (++cpt<10) {
		BF128 x; x.SetAll_0();
		int tc[80], ntc = w.Table3X27(tc);
		if (ntc<11) return 0;
		int c = tc[0],n=1;
		x.Set_c(c);
		uint32_t v= cells[c];
		for(int i=1;i<ntc;i++)
			if (cells[tc[i]] == v) {
				x.Set_c(tc[i]);
				n++;
			}
		if (n < 11) {
			w -= x;// clear this triplet
			continue;
		}
		// this is a potential tridagon
		cout << Char9out(v) << " triplet possible " << endl;
		cout << x.String3X(ws) << " possible cells all" << endl;
		for (int ibs = 0; ibs < 6; ibs++) {
			BF128 y = x & band3xBM[ibs];
			if (y.Count96() < 5) {
				cout << " kill ibs " << ibs << endl;
				x -= y;
			}
		}
		if (x.Count96() < 11) {
			cout << "killed band stack " << endl;
			return 0;
		}
		cout << x.String3X(ws) << " possible cells 4 box" << endl;
		 
		return 1;
	}
	return 0;// safety lane
}
//=========================================           solv81 functions

void SOLV81::InitSukaku() {
	//memset(this, 0, sizeof SOLV81);
	//g0 = g;
	unsolved_cells = bf128_3x;
	ccm[8] = bf128_3x;
	//for (int i = 0; i < 9; i++)dm[i] = bf128_3x;
	//for (int i = 0; i < 81; i++) cells[i] = 511;// all digits
	bug = 0;
}
void SOLV81::InitSlg(int* g) {
	memset(this, 0, sizeof SOLV81);
	g0 = g;
	//unsolved_cells = bf128_3x;
}
void SOLV81::Init(int* g) {
	memset(this, 0, sizeof SOLV81);
	g0 = g;
	unsolved_cells = bf128_3x;
	ccm[8] = bf128_3x;
	for (int i = 0; i < 9; i++)dm[i] = bf128_3x;
	for (int i = 0; i < 81; i++) cells[i] = 511;// all digits
	bug = 0;
	memset(s_uns, 0, sizeof s_uns);
	s_all.InitToSets();// all sets to 1
	s_uns[9] = s_all;
}
inline int SOLV81::Assign_a(int d, int c) {
	ad = d, ac = c;
#ifdef SEROUT
	if (serate.er >= SEROUT)
		cout << "tt-> assign " << d + 1 << cell_names[c] << endl;
#endif
	loop = 1;
	if (d < 0 || c < 0)return 1; // bug
	if (d > 8 || c > 80)return 1; // bug
	if (dm[d].Off_c(c)) return 1; // bug
	aseen=cell_z3x[c]; // cells seen by the target
	ats = seencells[c]; // 20 cells list
	atrcb = tcellsrcb3[c];
	return 0;
}
inline void SOLV81::Assign_b_cell_set() {
	// set unsolved and set count of cells
	unsolved_cells.Clear_c(ac);
	s_uns[0].Set324(ac + 243);
	{
		register int sd0 = 27 * ad;// sets of the digit
		for (int iu = 0; iu < 3; iu++) {
			register int u = atrcb[iu],  bit = 1 << u;
			s_uns[0].Set324(sd0 + u);
		}
	}
	for (int i = 1; i < 10; i++)s_uns[i] -= s_uns[0];

	// clean cell digits 
	register int bit = 1 << ad,
		r = cells[ac] & ~bit;
	cells[ac] = bit;
	// new count also index for old count
	register int ix = _popcnt32(r);

	// adjust cells status used for cells loop
	ccm[ix].Clear_c(ac);
	ccm[0].Set_c(ac);

	// _____________kill cell for other digits 
	const char* tx = t512v[r]; // list of digits in the cell 
	for (int i = 0; i < ix; i++) {
		register int j = tx[i] - '1';
		dm[j].Clear_c(ac);
		register int sd0 = 27 * j;// sets of the digit
		for (int iu = 0; iu < 3; iu++) {
			register int u = atrcb[iu], 
				cc = (dm[j]&units3xBM[u]).Count96();
			s_uns[cc].Set324(sd0 + u);
			s_uns[cc + 1].Clear324(sd0 + u);
		}
	}
}
int SOLV81::Assign(int dig, int cell) {
	//cout << "tt-> assign " << dig + 1 << cell_names[cell] << endl;
	if(Assign_a(dig,cell))return 1;
	Assign_b_cell_set();

	// kill digit in seen cells adjust cells digits
	BF128 wd = dm[dig] & aseen; // seen active cells for the digit
	register int sd0 = 27 * dig;// sets of the digit
	for (int ic = 0; ic < 20; ic++) {
		int cx = ats[ic] - 1;
		if (wd.On_c(cx)) {// cell to clean
			cells[cx] &= ~(1 << dig);
			int cc = _popcnt32(cells[cx]);
			s_uns[cc].Set324(243+cx);
			s_uns[cc + 1].Clear324(243 + cx);
			int u_2 = tcellsrcb[cx] & ~tcellsrcb[ac], un[2];
			bitscanforward(un[0], u_2);
			bitscanreverse(un[1], u_2);
			for (int iu = 0; iu < 2; iu++) {
				register int u = un[iu];
				BF128 w = dm[dig] & units3xBM[u];
				s_uns[w.Count96()].Clear324(sd0 + u);
				s_uns[(w - wd).Count96()].Set324(sd0 + u);
			}
		}
	}
	dm[dig] -= wd;

	//#define BF128FROM384(T,I,O) BF128 T;memcpy(o[i].bf.u32,T.bf.u32,12) 

	BF128FROM384(w, 0, s_uns);// Get s_uns[0] in BF128 w
	null_cells =( wd & ccm[0]) | (w&unsolved_cells) ;
	if (null_cells.isNotEmpty()) {
		ImageCandidatsShort();
		NameBf128List("wd  ", wd);
		NameBf128List("ccm0  ", ccm[0]);
		cout << " conflict null cells" << endl;
		return 2;// conflict now empty cells
	}
	// reduce the count by 1 for these cells
	for (int i = 1; i < 9; i++) {
		BF128 wwc = wd & ccm[i];
		ccm[i] -= wwc;
		ccm[i - 1] |= wwc;
	}
	if(0)for (int i = 0; i < 12; i++) {// 27 sets
		int all = 0;
		cout << " status i=" << i+1 << endl;
		for (int j = 0; j < 10; j++) {//  ass or number of cells or digits
			int v = s_uns[j].bf.u32[i];
			if (v)cout << Char27out(v) << " " << j << endl;
			all |= v;
		}
		cout << Char27out(all) << " all" << endl;
		NameBf128List("ccm0  ", ccm[0]);


	}
	return 0;
}
#define CHEKFALSE
int SOLV81::Clear(int dig, int cell) {
#ifdef CHEKFALSE
	if (g0[cell] == dig) {
		cout << "bug kill a good " << dig + 1 << cell_names[cell]<< endl;
		bug = 1;		return 1;	}
	if (dm[dig].Off_c(cell)) {
		cout << "bug kill empty " << dig + 1 << cell_names[cell]
			<< endl;
		bug = 1;	return 1; 	}
#endif		
#ifdef SEROUT
	if (serate.er >= SEROUT)
		cout << "tt-> clear " << dig + 1 << cell_names[cell] << endl;
#endif
	if (dm[dig].Off_c(cell)) return 0;// no redundancy
	dm[dig].Clear_c(cell);
	int  bit = 1 << dig; 	cells[cell] ^= bit;
	int ix = _popcnt32(cells[cell]);// new count also index for old count
	if (!ix)return 1;// empty cell now should never be
	ccm[ix].Clear_c(cell);	ccm[ix-1].Set_c(cell);
	s_uns[ix].Set324(243 + cell);
	s_uns[ix + 1].Clear324(243 + cell);
	register int sd0 = 27 * dig,// sets of the digit
		*rcb = tcellsrcb3[cell];
	for (int iu = 0; iu < 3; iu++) {
		register int u = rcb[iu],
			cc = (dm[dig] & units3xBM[u]).Count96();
		s_uns[cc].Set324(sd0 + u);
		s_uns[cc + 1].Clear324(sd0 + u);
	}
	return 0;
}
void SOLV81::Clean(int dig, BF128& c) {
	c &= dm[dig];// safety be sure to have them
	int tc[81], ntc = c.Table3X27(tc);
	for (int i = 0; i < ntc; i++)	Clear(dig, tc[i]);
}
void SOLV81::CleanDiag(int dig, BF128& c) {
	BF128 w; w.Diag3x27(c);
	Clean(dig, w);
}
void SOLV81::CleanCell(int cell,int digs ){
	for (int i = 0; i < 9; i++)
		if (digs & (1 << i))Clear(i, cell);
}

int SOLV81::GoSudoku(char* puz) {
	for (int i = 0; i < 81; i++)if (puz[i] != '.') {
		int dig = puz[i] - '1';
		if (dig < 0 || dig>8) return 1;
		if (Assign(dig, i)) {
			cout << " bug init " << dig << " " << i << endl;
			return 1;
		}
	}
	if(0){
		cout << " test set live update" << endl;
		for (int i = 0; i < 12; i++) {// 27 sets
			int all = 0;
			cout << " status i=" << i+1 << endl;
			for (int j = 0; j < 10; j++) {//  ass or number of cells or digits
				int v = s_uns[j].bf.u32[i];
				if (v)cout << Char27out(v) << " " << j << endl;
				all |= v;
			}
			cout << Char27out(all) << " all" << endl;
		}

		for (int i = 0; i < 10; i++) {
			cout << i << "status s_uns" << endl;
			s_uns[i].Status();
		}
	}

	return 0;
}
//________________ solve mode no contradiction
int SOLV81::DoSingles() {
	loop = 1;
	int cpt = 0;
	while (loop > 0) {
		if (unsolved_cells.isEmpty()) return 0;
		loop = 0;
		DoLastInCell();
		DoLastInUnit();
		if (bug) break;
	}
	return 0;

}
void SOLV81::DoLastInCell() {
	BF128 w = unsolved_cells & ccm[0];
	if (w.isEmpty())return;
	int tc[81], ntc = w.Table3X27(tc);
	for (int i = 0; i < ntc; i++) {
		int cell = tc[i], dig;
		bitscanforward(dig, cells[cell]);// get the dig
		if (solve.opp & 2)cout << " last in cell " << dig+1 << " " << cell+1 << endl;
		if (Assign(dig, cell)) {
			cout << " bug last in cell " << dig+1 << " " << cell+1 << endl;
			bug = 1; return;
		}
	}
}
void SOLV81::DoLastInUnit() {
	for (int iu = 0; iu < 27; iu++) {
		BF128 w = unsolved_cells & units3xBM[iu];
		if (w.isEmpty())continue;
		if (w.Count() == 1) {// last cell in unit
			int cell = w.getFirstCell(), dig;
			bitscanforward(dig, cells[cell]);// get the dig
			if (solve.opp & 2)cout << " last cell in unt " << iu + 1 << " d " << dig + 1 << " c " << cell + 1   << endl;
			if (Assign(dig, cell)) {
				cout << " bug last cell in unt " << iu + 1 << " d " << dig + 1 << " c " << cell + 1 << endl;
			}
			continue;
		}
		for (int id = 0; id < 9; id++) {
			BF128 wd = w & dm[id];
			if (wd.Count() == 1) {//digit  last cell in unit
				int cell = wd.getFirstCell();
				if (solve.opp & 2)cout << "  last cell for digit " << id + 1 << " c " << cell + 1 << " unit " << iu + 1 << endl;
				if (Assign(id, cell)) {
					cout << " bug last cell for digit  " << id + 1 << " c " << cell + 1 << " unit " << iu + 1 << endl;
					bug = 1; return;
				}
				w &= unsolved_cells; // update w
			}
		}
	}
}
int SOLV81::DoLastInUnitMF(int f) {
	int iret = 0;
	for (int id = 0; id < 9; id++) {
		if (!(f & (1 << id))) continue; //not a floor digit
		//cout << "try digit " << id + 1 << endl;
		BF128 wd =  dm[id];
		for (int iu = 0; iu < 27; iu++) {
			BF128 wu = units3xBM[iu],wud=wu&wd;
			//cout << iu << " " << wud.Count() << " " << wud.Count96() << endl;
			if (wud.isEmpty()) return -1;// no room for the digit
			wud &= unsolved_cells ;
			if (wud.Count() == 1) {//digit  last cell in unit
				int cell = wud.getFirstCell();
				Assign(id, cell);
				iret++;
				//cout << "  ass digit unit " << id + 1 << " " << cell + 1 << " " << iu + 1 << endl;				Assign(id, cell); iret++;
				wd = dm[id]; // update wd
			}
		}
	}	
	return iret;
}

#ifdef DEKON
//________________ TE mode assign false then  look for contradiciton
int SOLV81::DoSinglesTE() {

	loop = 1;
	int cpt = 0;
	while (loop > 0) {
		if (unsolved_cells.isEmpty()) return 0;
		loop = 0;
		if (DoLastInCellTE()) return 1;;
		if(DoLastInUnitTE()) return 1;
	}
	return 0;
}
int  SOLV81::DoLastInCellTE() {
	BF128 w = unsolved_cells & ccm[0];
	if (w.isEmpty())return 0;
	int tc[81], ntc = w.Table3X27(tc);
	for (int i = 0; i < ntc; i++) {
		int cell = tc[i], dig,v= cells[cell];
		if (!v) {
			if (sgo.vx[2] > 1)cout << " contradiction empty cell " << endl;
			return 1;
		}
		bitscanforward(dig, cells[cell]);// get the dig
		//cout << " lic " << dig + 1 << " " << cell + 1 << endl;
		if (Assign(dig, cell)) {
			if (sgo.vx[2] > 1)cout << " contradiction "   << endl;
			return 1;
		}
	}
	return 0;
}
int SOLV81::DoLastInUnitTE() {
	for (int iu = 0; iu < 27; iu++) {
		BF128 w = unsolved_cells & units3xBM[iu];
		if (w.isEmpty())continue;
		if (w.Count() == 1) {// last cell in unit
			int cell = w.getFirstCell(), dig;
			bitscanforward(dig, cells[cell]);// get the dig
		//	cout << " liu " << dig + 1 << " " << cell + 1 << " " << iu + 1 << endl;
			if (Assign(dig, cell)) {
				if(sgo.vx[2]>1)cout << "contradiction last cell in unit "  << endl;
				return 1;
			}			
			continue;
		}
		for (int id = 0; id < 9; id++) {
			BF128 wd = w & dm[id];
			if (wd.Count() == 1) {//digit  last cell in unit
				int cell = wd.getFirstCell();
				//cout << " ldiu " << id + 1 << " " << cell + 1 << " " << iu + 1 << endl;
				if (Assign(id, cell)) {
					if (sgo.vx[2] > 1)cout << " contradiction last cell for digit unit " << endl;
					return 1;
				}
				w &= unsolved_cells; // update w
			}
		}
	}
	return 0;
}
#endif
//______________________ debugging code
void Linexx() {
	cout << '|';
	for (int i1 = 0; i1 < 3; i1++) {
		for (int j = 0; j < 30; j++) cout << '+';
		cout << '|';
	}
	cout << endl;
}
void SOLV81::ImageCandidats(int known) {
	Linexx();
	for (int ib = 0, j = 0; ib < 3; ib++) {
		for (int irow = 0; irow < 3; irow++) {
			cout << '|';
			for (int i1 = 0; i1 < 3; i1++) {
				for (int i2 = 0; i2 < 3; i2++, j++) {
					uint32_t v = cells[j];
					if (v >= 512) v = 0;// safety
					cout << " " << t512v[v];
				}
				cout << '|';
			}
			cout << endl;
		}
		Linexx();
	}
}

void SOLV81::ImageCandidatsShort() {
	// set column length
	char ws[110]; ws[109] = 0;
	char cl[9]; memset(cl, 2, sizeof cl);
	for (int i = 0; i < 81; i++) {
		int v= cells[i],col=i%9,n=_popcnt32(v)+1;
		if (n > cl[col])cl[col] = n;
	}
	int totl = 3; 
	for (int i = 0; i < 9; i++)totl += cl[i];
	ws[totl] = 0;
	//cout << "totl =" << totl << endl;
	cout << endl;
	for (int ib = 0, j = 0; ib < 3; ib++) {
		for (int irow = 0; irow < 3; irow++) {
			cout << '|';
			for (int i1 = 0; i1 < 3; i1++) {
				for (int i2 = 0; i2 < 3; i2++, j++) {
					uint32_t v = cells[j],l= cl[j%9];
					if (v >= 512) v = 0;// safety
					memcpy(ws, t512v[v], l);
					ws[l - 1] = ' ';// if 9 digits force one blank
					ws[l] = 0;
					cout << ws;
				}
				cout << '|';
			}
			cout << endl;
		}
		if (ib < 2) {
			memset(ws, '+', totl); cout << ws << endl;	}
	}
	cout << endl << endl;
}


void Linenx(int n) {
	cout << '|';
	for (int i1 = 0; i1 < 3; i1++) {
		for (int j = 0; j < 3*n; j++) cout << '+';
		cout << '|';
	}
	cout << endl;
}
void SOLV81::ImageMulti(int digs, int dummy, int known) {
	if (dummy & digs)return; // safety should not be
	if ((dummy | digs) > 0x1ff) return;// safety should not be
	int ncol = _popcnt32(digs) + 2;
	if (ncol > 9) return; // no reason to be here  > 7 digits
	int cellsw[81];
	memcpy(cellsw, cells, sizeof cellsw);
	char cdummy = t512v[dummy][0];
	for (int i = 0; i < 81; i++) {
		int c = cellsw[i] & digs;
		if (!c) { cellsw[i] = 0; continue; }
		if (c == cellsw[i]) continue;// no extra digit
		cellsw[i] = c|dummy;
	}
	Linenx(ncol);
	for (int ib = 0, j = 0; ib < 3; ib++) {
		for (int irow = 0; irow < 3; irow++) {
			cout << '|';
			for (int i1 = 0; i1 < 3; i1++) {
				for (int i2 = 0; i2 < 3; i2++, j++) {
					uint32_t v = cellsw[j];
					if (!(v & dummy)) {
						char w[10];
						memcpy(w, t512v[v], 10);
						w[ncol - 1] = 0;
						cout << " " << w;
					}
					else {
						v &= ~dummy;
						char w[10];
						memcpy(w, t512v[v], 10);
						w[ncol - 2] = 0;
						cout << " +" << w;
					}
				}
				cout << '|';
			}
			cout << endl;
		}
		Linenx(ncol);
	}
}


void SOLV81::ImageOne(int dig,int known) {
	BF128 w = dm[dig];
	if (!known) w &= unsolved_cells;
	for (int ib = 0, j = 0; ib < 3; ib++) {
		for (int irow = 0; irow < 3; irow++) {
			cout << ' ';
			for (int i1 = 0; i1 < 3; i1++) {
				for (int i2 = 0; i2 < 3; i2++, j++) {
					if (w.On_c(j)) cout << dig + 1;
					else cout << '.';
				}
				cout << ' ';
			}
			cout << endl;
		}
		cout << endl;
	}
}
