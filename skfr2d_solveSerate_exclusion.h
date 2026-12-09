
/* pair/triplet exclusion
here is an example of pair exclusion in band 3
The process gives the same result as SE

457  156   2      |1367   9     13467  |8    35    57
78   3     1678   |5      1267  167    |679  4     279
9    56    4567   |367    23467 8      |367  235   1
 aligned pair exclusion for 5r7c1 using base cells r7c1 and r9c7 ;
 using excluding cells r7c8 ; r7c9 ; r9c2 ;
 5 r7c1can be seen not valid in a brute force analysis 
 using all 2/3 digits cells of the band as sets.
 r9c7 base and 5r7c1 target see r7c8 r7c9 r9c2 bi values 
 5 r7c1 is not possible.

*/
struct SER62 {
	SLG slg;
	DM9 active_elims_bs[6];// SLG result on band/stack
	DM9 elims75;

	BF128 bs_cells_elim,wbs, wbs2,wbs23, wbs23r; //band stack unsolved...
	BF128 cx_seen, cy_seen, cz_seen,cxys_and,cxys_or, cxyzs_and;
	BF128 wbsc12,wbsc3;// possible third cell
	BF128 wbsu, wbsu23, wbsun23, wbsucz; //unit...
	BF128 wtw2,wtw3,  // seen by 1|2 / 3 cells
		wexc2,wexc3; // exclusion cells after 2/3 cells
	BF128 wbs4c;
	BF128 zbase,bs_base,xybase,xyzbase,xyseen,wbs23f; // as in skfr1
	int cb[3];// base cells for triplet
	BF128 wbsd, wbs2d,wbs23d; //same for digit d
	BF128 wa, wa2,wwseen,y;// same for cell ca
	SOLV81* p,*pr;
	int ibs,irc, id, ca;// band/stack  digit cella 
	int active_bs;// 6 bits
	int va,vax;
	int cx, cy, cz, cz4, vx, vy, vz, vz4, vxy, vxyz, v4;

	int IsBandStack();// SLG elims band stack
	int Pat_ca(SOLV81* s);
	int Go75(); int Go75bs(); int Go75bs_cx();
	int Go75Slg();
	void AddCell(int c);	
	SER62();
	void Outa() {
		cout << "see bs " << ibs + 1 << " dig " << id + 1 << " ";
		NameBf128List(" pairs  ", wbs2d);
	}
	void Outb() {
		cout << "see bs " << ibs + 1 << " dig " << id + 1 << " "
			<< "  ca  " << cell_names[ca] ;
		NameBf128List(" seen  ", wwseen, 0);
		NameBf128List(" more y ", y);

	}
	void Outc() {
		cout << "see bs " << ibs + 1 << " dig " << id + 1 << " "
			<< "  ca  " << cell_names[ca] ;
		NameBf128List(" seen  ", wwseen, 0);
		NameBf128List(" y for more  ", y);

	}

}ser62;
SER62::SER62() {
	p = &solve.sv81w;// current status
	pr = &solve.svr;// status start of a step
}

int SER62::Pat_ca(SOLV81* s) {
	va = s->cells[ca];// contains the digit
	vax = va & ~(1 << id); // must see a cell in wa2
	wa = wbsd & cell_z3x[ca];
	wa2 = wa & wbs2d;
	if ((uint32_t)wa2.Count96() < _popcnt32(vax)) return 0;
	wwseen.SetAll_0();
	while (vax) {
		int d; bitscanforward(d, vax);
		vax ^= (1 << d);
		BF128 w = wa2 & s->dm[d];
		if (w.isEmpty())return 0;
		//cout << cell_names[w.getFirstCell()] << " added" << endl;
		wwseen |= w;
	}
	vax = va & ~(1 << id);
	if(va==vax)	y = wbsd - wwseen;
	else y=wa - wwseen;// last cell must see ca if contains digit
	y.Clear_c(ca);

	if (y.isEmpty())return 0;
	//Outc();
	
	// must be a y with wwseen in view
	while (vax) {
		int d,cc; bitscanforward(d, vax);
		vax ^= (1 << d);
		BF128 w = wa2 & s->dm[d], ws; ws.SetAll_0();
		// not sure to have only one cell here
		while ((cc = w.getFirstCell()) >= 0) {
			w.Clear_c(cc);
			ws |= cell_z3x[cc];
		}
		y &= ws;
	}
	if (y.isEmpty())return 0;
	//Outb();
	s->Clean(id, y);
	serate.SetRating(62);
	return 1;
}
int SOLV81::DoEr62() {//aligned pair exclusion
	//cout << "entry new DoEr62()  "  << endl;
	int iret = 0;
	//cout << Char9out(serate.isbs23) << " possible ER62" << endl;
	for (  ser62.ibs = 0; ser62.ibs < 6; ser62.ibs++) {
		ser62.wbs = unsolved_cells & band3xBM[ser62.ibs];
		ser62.wbs2 = ser62.wbs & ccm[1];
		if (ser62.wbs2.Count96() < 3) continue;
		for (ser62.id = 0; ser62.id < 9; ser62.id++) {
			ser62.wbsd = dm[ser62.id] & ser62.wbs;
			ser62.wbs2d = ser62.wbsd & ccm[1];
			if (ser62.wbs2d.Count96() < 3) continue;
			//ser62.Outa();
			BF128 x = ser62.wbs - ser62.wbs2d;// one extra cell  
			while ((ser62.ca = x.getFirstCell()) >= 0) {
				x.Clear_c(ser62.ca);
				if (ser62.Pat_ca(this)) iret++;;
			}
		}
	}
	return iret;
}

int SER62::Go75() {//aligned triplet exclusion
	//cout << "entry new DoEr75()  " << endl;
	int iret = 0,bit;
	elims75.Init();
	for (ibs = 0,bit=1; ibs < 6; ibs++,bit<<=1) {
		if (!(bit & active_bs)) continue;// no elim expected
		wbs= p->unsolved_cells & band3xBM[ibs];
		wbs23 = wbs & (p->ccm[1] | p->ccm[2]);
		if (wbs23.Count96() < 3) continue;
		wbs23r=wbs23;
		DM9& we = active_elims_bs[ibs];// 
		bs_cells_elim = we.Getd(0);
		for(int i=1;i<9;i++)bs_cells_elim|= we.Getd(i);
		iret += Go75bs();
	}
	if (iret) {// do elims stored in elims75
		for (int i = 0; i < 9; i++)if (elims75.Getd(i).isNotEmpty()) {
			BF128 w = elims75.Getd(i);
			p->Clean(i, w);	}
		serate.SetRating(75);
	}
	return iret;
}
int SER62::Go75bs() {
	int iret = 0;
	//  take first cell with elim
	BF128 x = bs_cells_elim;
	while ((cx = x.getFirstCell()) >= 0) {		
		x.Clear_c(cx);	vx = p->cells[cx];
		cx_seen = wbs23r & cell_z3x[cx];
		wbs.Clear_c(cx); wbs23.Clear_c(cx);// no redundancy 		
		if (cx_seen.Count96() < 2) continue;
		iret += Go75bs_cx();
	}
	return iret;
}
int SER62::Go75bs_cx() {// after first  cell with elim(s)
	BF128 y = wbs;
	while ((cy = y.getFirstCell()) >= 0) {
		y.Clear_c(cy);	vy = p->cells[cy];	vxy = vx | vy;
		cy_seen = wbs23r & cell_z3x[cx];
		cxys_and = cx_seen & cy_seen;
		if (cxys_and.Count96() < 2) continue;
		// third any cell but minimum one exclusion cell
		wbsc12.Set_to_c(cx); wbsc12.Set_c(cy);
		BF128 z = wbs;
		if ((wbsc12 & wbs23r).isEmpty())z &= wbs23;
		while ((cz = z.getFirstCell()) >= 0) {
			z.Clear_c(cz);	vz = p->cells[cz]; vxyz = vxy | vz;
			wbsc3 = wbsc12; wbsc3.Set_c(cz);
			cz_seen = wbs23r & cell_z3x[cz];
			cxyzs_and = cxys_and & cz_seen;
			if (cxyzs_and.Count96() < 2) continue;
			int ir = Go75Slg();
			if (ir) {	return 1;		}
		}
	}
	return 0;
}

void SER62::AddCell(int c) {// cell is here set and link
	slg.tsc[slg.ntsc++] = c;
	int v = p->cells[c], d;
	BF128 wl = wbs & cell_z3x[c];
	while (v) {
		bitscanforward(d, v); v ^= 1 << d;
		slg.lfield[d].Set_c(c);
	}
}
int SER62::Go75Slg() {// 3 cells possible  pot list for exclus cells
	// keep only excl cells with digits of the base
	vxyz = vx | vy | vz;
	int tex[20], ntex=0,c,v;
	BF128 x = cxyzs_and;
	while ((c = x.getFirstCell()) >= 0) {
		x.Clear_c(c);	v = p->cells[c];
		if (v & ~vxyz)cxyzs_and.Clear_c(c);
		else tex[ntex++] = c;
	}
	if (ntex < 2) return 0;
	// use SLG engine to find eliminations
	slg.InitFromSolve();	memset(slg.orf, 0, sizeof slg.orf);
	AddCell(cx); AddCell(cy); AddCell(cz); 
	for(int i = 0; i < ntex;i++)AddCell(tex[i]);
	int ir = slg.Expand_sc_ld(1);// 
	if (ir) {// in serate must be one base cell
		int aig = 0;
		xyzbase.SetAll_0(); 
		xyzbase.Set_c(cx); xyzbase.Set_c(cy); xyzbase.Set_c(cz);
		for (int i = 0; i < 9; i++) {
			slg.rclean1[i] &= xyzbase;
			if (slg.rclean1[i].isNotEmpty())aig = 1;
		}
		if (!aig) return 0;
		elims75.Orx(slg.rclean1);
#ifdef SEROUT
		cout << "triplet exclusion active  elims" << endl;
		for (int i = 0; i < 9; i++)if (slg.rclean1[i].isNotEmpty()) {
			cout << " dig " << i + 1;
			NameBf128List(" e: ", slg.rclean1[i]);
		}
		cout << "base cells " << cell_names[cx] << " "
			<< cell_names[cy] << " " << cell_names[cz] << " ";
		NameBf128List(" exclusion: ", cxyzs_and);
#endif
		return 1;
	}
	return 0;
}

int SER62::IsBandStack() {// Solve all cells  as sets
	//cout << "R62 band/stack" << endl;
	active_bs = 0;
	for (int ibs = 0; ibs < 6; ibs++) {
		slg.InitFromSolve();
		memset(slg.orf, 0, sizeof slg.orf);
		BF128 cfield = p->unsolved_cells & band3xBM[ibs];
		// link field per digit
		for (int i = 0; i < 9; i++)
			slg.lfield[i] = p->dm[i] & cfield;
		// store sets by size
		for (int ic = 1; ic < 5; ic++) {// sets by size
			BF128 x = cfield;
			if (ic < 4) { x &= p->ccm[ic]; cfield -= x; }
			int cell;
			while ((cell = x.getFirstCell()) >= 0) {
				x.Clear_c(cell);
				slg.tsc[slg.ntsc++] = cell;
			}
		}
		//slg.Status(1);
		int ir = slg.Expand_sc_ld(1);// 
		if (ir) {
			active_bs |= 1 << ibs;
			active_elims_bs[ibs].Copy(slg.rclean1);
		}
	}
	return active_bs;
}

