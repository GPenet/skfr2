#pragma once


struct SLG {// sets links group
	//============================ link field and results
	BF128 lfield[9], orf[9],allcells,cellslinks;
	BF128 rclean1[9];// back clean in serate mode 
	//============================ list of sets/links
	BF128 tsd[243], tld[243] ;// digit unit
	int tsc[80], * tcl, ntsc, ntlc, ntsd, ntld,
		digmulbf,digmul; // digit used for multi floors out (9 bits field)
	SOLV81  sv,svl;
	BF128 dsets[240],*tdl; // digits sets/lnks
	int dig1;// digit if one floor or dummy digit multi floors
	//=============================== process
	void InitFromSolve();
	void Initdigm(int dbf) {
		digmulbf = dbf;
		bitscanforward(digmul, dbf);
	}
	void InitLinks() { tdl = &dsets[ntsd]; tcl = &tsc[ntsc];	}
	void AddClink(int cell);
	void BuildLinkfield();
	//================================
	void NewSol(BF128* sol,int debug=0) {
		for (int i = 0; i < 9; i++) {
			char ws[82]; ws[81] = 0;
			if (debug) {
				BF128 w = sol[i] & lfield[i];
				if (w.isNotEmpty())
					cout << w.String3X(ws) << " sol dig " << i + 1 << endl;
			}

			orf[i] |= sol[i];
		}
	}
	int Clean(int seratemode=0); 
	int Clean1(int modeserate=0);
	int CleanMult();
	//===============================expand solve no triple point in sets
	int Expand1_sd_ld(int cc=0,int modeserate=0);// one floor rows sets all or column sets
	int Expand_sc_ld(int modeserate=0);// cells sets, digit lnks
	//=============== any mix general case
	int Expand_sc_ldm();// same multi floors
	//=============== any mix general case
	int Expand(int seratemode = 0);//  any mix of sets/links
	void Expand_Cells();
	void Expand_Digits();
	int Expand_Biv(int modeserate=0);
	void Status(int mode);
	int AllBiValues(int modeserate = 0);
	void DumpElims() {
		cout << "elims list from slg" << endl;
		for (int i = 0; i < 9; i++) if (rclean1[i].isNotEmpty()) {
			cout << i + 1;
			NameBf128List(" elims", rclean1[i]);
		}
	}
}slgybiv,slgxybiv;
void SLG::Status(int mode ) {
	cout << "slg status  ntsc="<<ntsc << "  ntsd=" << ntsd
		<< endl;
	char ws[82]; ws[81] = 0;
	if (mode & 1) {// list of sets

		for (int i = 0; i < ntsc; i++) {
			int cell = tsc[i];
			cout << Char9out(sv.cells[cell]) <<" " << cell_names[cell] << endl;
		}
		for (int i = 0; i < ntsd; i++) {
			BF128 w = tsd[i];
			cout << " tsd dig " << w.bf.u32[3]+1;
			NameBf128List(" cells " , w);
		}
		for (int i = 0; i < 9; i++) {
			BF128 w = lfield[i];
			if (w.isNotEmpty())
				cout << w.String3X(ws) << " lf dig " << i + 1
				<< " " << w.Count96() << endl;

		}
		return;
		cout << cellslinks.String3X(ws)
			<< " cells as links for digits sets " << cellslinks.Count96() << endl;
	}
}

void SLG::InitFromSolve() {
	ntsc = ntsd = ntlc = ntld = 0;
	cellslinks.SetAll_0();
	sv = solve.sv81w;
	memset(rclean1, 0, 9 * sizeof  rclean1[0]);
	memset(lfield, 0, 9 * sizeof  lfield[0]);
}
void  SLG::AddClink(int cell) {
	allcells.Set_c(cell);
	cellslinks.Set_c(cell);
	int  v = sv.cells[cell];
	int ix = _popcnt32(v);
	const char* tx = t512v[v]; // list of digits in the cell
	for (int i = 0; i < ix; i++) {
		register int j = tx[i] - '1';
		lfield[j].Set_c(cell);
	}

}

void SLG::BuildLinkfield() {// and init sols
	memset(lfield, 0, sizeof lfield);
	memset(orf, 0, sizeof orf);
	// or of all linksets in lfield
	for (int i = 0; i < ntlc; i++) {
		int cell = tcl[i], v=sv.cells[cell];
		int ix = _popcnt32(v);
		const char* tx = t512v[v]; // list of digits in the cell
		for (int i = 0; i < ix; i++) {
			register int j = tx[i] - '1';
			lfield[j].Set_c(cell);
		}
	}
	for (int i = 0; i < ntld; i++) {
		BF128 w = tld[i];
		uint32_t d = w.bf.u32[3];
		w.bf.u32[3]=0;
		lfield[d]|=w;
	}
	if (0) {
		char ws[82]; ws[81] = 0;
			cout << "linkfield " << endl;
		for(int i=0;i<9;i++)
			if (lfield[i].isNotEmpty()) {
				cout << lfield[i].String3X(ws) << " dig " << i + 1 << endl;
			}
	}
}
int SLG::CleanMult() {
	int iret = 0;
	for (int i = 0; i < 9; i++) {
		BF128 w = lfield[i] - orf[i];
		//w &= solve.sv81w.dm[i]; // no double clean
		if (w.isEmpty())continue;
		//iret=1;		solve.sv81w.Clean(i, w);
		/*if (sgo.bfx[9] & 8)*/ {
			char ws[82]; ws[81] = 0;
			cout << w.String3X(ws) << " clean for digit " << i + 1 << endl;
		}
	}
	return iret;
}
int SLG::Clean(int modeserate) {
	char ws[82]; ws[81] = 0;
	int iret = 0;
	for (int i = 0; i < 9; i++) {
		BF128 w = lfield[i] - orf[i];
		w &= solve.sv81w.dm[i]; // no double clean
		if (w.isEmpty())continue;
		rclean1[i] = w; iret = 1;
		if (modeserate)continue;
		solve.sv81w.Clean(i, w);
	}
	return iret;
}

int SLG::Clean1(int modeserate) {
	BF128 w = lfield[0] - orf[0];
	w &= solve.sv81w.dm[dig1]; // no double clean
	if (w.isEmpty())return 0;
	if (modeserate) { rclean1[dig1] = w; return 1; }
	solve.sv81w.Clean(dig1, w);
	return 1;
}
//==================== expand one floor
int SLG::Expand1_sd_ld(int cc,int modeserate) {// one floor set in rows
struct SPOTs {
	BF128  pcells,field;
	int  cell, ispot;
	int GetCell() {
		cell = pcells.getFirstCell();
		if(cell<0) return -1;
		pcells.Clear_c(cell);
		if (field.Off_c(cell)) return -2;
		return cell;
	}
	void Godig() {	ispot++;field -= cell_z3x[cell];}
	void GodigCol() { ispot++; field -= Seencolbox[cell]; }

}spots[10],* s, * sp;	
if (modeserate > 1)cout << " exp sd ld in test" << endl;
	memset(spots, 0, sizeof spots[0]);
	memset(orf, 0, sizeof orf[0]);
	s = spots; s->pcells = tsd[0];
	memcpy(&s->field, lfield, sizeof lfield[0]);
	while (1) {
		register int cell = s->GetCell();
		if (cell == -2)continue;// dead
		if (cell<0) {	// end of spot
			if (s->ispot) { s--; continue; }
			if (orf[0].isEmpty()) 	return 2;			
			return Clean1(modeserate); 
		}
		sp = s; s++;// skip to next spot
		*s = *sp;
		if(cc)s->GodigCol();else s->Godig();
		if (s->ispot == ntsd) {// one sol
			orf[0] |= s->field;	s--; continue;	}
		s->pcells = tsd[s->ispot];		continue;
	}
	return 0;
}
//==================== expand one unit one band ...
struct SLGSPOTCELL {
	BF128 ass, dead, field[9];
	int pdigits, cell, dig, ispot;
	inline void Nextd() {
		bitscanforward(dig, pdigits);
		pdigits ^= 1 << dig;	}
	inline int Killed() {	return field[dig].Off_c(cell);	}
	int GetDig() {
		bitscanforward(dig, pdigits);
		pdigits ^= 1 << dig;	
		if (field[dig].Off_c(cell)) return 1;
		return 0;
	}
	void Godig(int debug=0) { ispot++;	
	if (debug) cout << dig + 1 << cell_names[cell] << " spot " << ispot << endl;
		field[dig] -= cell_z3x[cell]; }
	inline void Gom() { field[dig] -= cell_z3x[cell]; }
}spc[81];
int SLG::Expand_sc_ldm() {
	SLGSPOTCELL* s, * sp;
	memset(spc, 0, sizeof spc[0]);
	s = spc; s->cell = tsc[0];
	s->pdigits = sv.cells[s->cell];
	memcpy(s->field, lfield, sizeof lfield);
	cout << "start multi ntsc= "<<ntsc << endl;
	while (1) {
		if (!s->pdigits) {// end of cell
			if (s->ispot) { s--; continue; }
			return CleanMult();
		}
		s->Nextd();
		cout << s->ispot<<" "<<s->dig+1 << " " << s->cell+1 << endl;
		if(s->dig!=digmul && s->Killed()) continue;// dead digit
		sp = s; s++;// skip to next spot
		*s = *sp; s->ispot++;
		if (s->dig != digmul) 	s->Gom();
		if (s->ispot == ntsc) {// one sol
			cout << "one sol" << endl;
			NewSol(s->field);	s--; continue;
		}
		s->cell = tsc[s->ispot];
		s->pdigits = sv.cells[s->cell];
		continue;
	}
	return 0;
}
int SLG::Expand_sc_ld(int modeserate) {
	int debug = (modeserate > 1);
	if(debug)cout << "expand sc_ld mode " << modeserate << endl;
	//char ws[82]; ws[81] = 0;
	SLGSPOTCELL* s, * sp;
	memset(spc, 0, sizeof spc[0]);
	memset(orf, 0, sizeof orf);
	s = spc; s->cell = tsc[0];	s->pdigits = sv.cells[s->cell];
	memcpy(s->field, lfield, sizeof lfield);
	while (1) {
		if (!s->pdigits) {// end of cell
			if (s->ispot) { s--; continue; }	
			return Clean(modeserate);
		}
		if (s->GetDig()) continue;// dead digit
	
		sp = s; s++;// skip to next spot
		*s = *sp; s->Godig(debug);
		if (s->ispot == ntsc) {// one sol
			NewSol(s->field,debug);	s--; continue;	}
		s->cell = tsc[s->ispot];	s->pdigits = sv.cells[s->cell];
		continue;
	}
	return 0;
}
void SLG::Expand_Cells() {
	SLGSPOTCELL* s, * sp;
	memset(spc, 0, sizeof spc[0]);
	s = spc; s->cell = tsc[0];	s->pdigits = sv.cells[s->cell];
	memcpy(s->field, lfield, sizeof lfield);
	while (1) {
		if (!s->pdigits) {// end of cell
			if (s->ispot) { s--; continue; }
			return;// Clean();
		}
		if (s->GetDig()) continue;// dead digit
		sp = s; s++;// skip to next spot
		*s = *sp; s->Godig();
		if (s->ispot == ntsc) {// one sol
			NewSol(s->field);	s--; continue;
		}
		s->cell = tsc[s->ispot];	s->pdigits = sv.cells[s->cell];
		continue;
	}
}
void SLG::Expand_Digits() {// digit sets after cells or direct
	struct SPOTs {
		BF128  pcells, field;
		int  cell, ispot;
		int GetCell() {
			cell = pcells.getFirstCell();
			if (cell < 0) return -1;
			pcells.Clear_c(cell);
			if (field.Off_c(cell)) return -2;
			return cell;
		}
		void Godig() { ispot++; field -= cell_z3x[cell]; }
	}spots[10], * s, * sp;

	memset(spots, 0, sizeof spots[0]);
	memset(orf, 0, sizeof orf[0]);
	s = spots; s->pcells = tsd[0];
	memcpy(&s->field, lfield, sizeof lfield[0]);
	while (1) {
		register int cell = s->GetCell();
		if (cell == -2)continue;// dead
		if (cell < 0) {	// end of spot
			if (s->ispot) { s--; continue; }
			return ;
		}
		sp = s; s++;// skip to next spot
		*s = *sp; s->Godig();
		if (s->ispot == ntsd) {// one sol
			orf[0] |= s->field;	s--; continue;
		}
		s->pcells = tsd[s->ispot];		continue;
	}
}

int  SLG::Expand(int seratemode) {
	cout << "entry expand" << endl;
	Status(1);
	//if(!ntld)return Expand_sc_ld();

	return 0;
}
//========== All Bivalues from the list of bi values
int SLG::AllBiValues(int modeserate ) {
	InitFromSolve();
	memset(lfield, 0, sizeof lfield);
	memset(orf, 0, sizeof orf);
	BF128 dmu[9];
	for (int i = 0; i < 9; i++)
		dmu[i] = sv.dm[i] & sv.unsolved_cells;
	// get bi values as sets and link field
	for (int ib = 0; ib < ntsbiv; ib++) {
		S_B324& sb = s_b324[tsbiv[ib]];
		//cout << ib << "->>"; sb.Out();
		AddClink(sb.c1);
		if(sb.c2!=sb.c1)AddClink(sb.c2);
		lfield[sb.d1] |= dmu[sb.d1] & cell_z3x[sb.c1];
		lfield[sb.d2] |= dmu[sb.d2] & cell_z3x[sb.c2];
	}
	/*
	for (int i = 0; i < 9; i++) {
		char ws[82]; ws[81] = 0;
		BF128 w = lfield[i];
		if (w.isNotEmpty())
			cout << w.String3X(ws) << " lf dig " << i + 1
			<< " " << w.Count96() << endl;

	}
	*/
	return Expand_Biv(modeserate);
}
struct SLGSPOTBIV {
	BF128 ass,dass[9], field[9];
	int  cell, dig, ispot,icand,ibiv,isb;
	S_B324* sb;
	void Init();
	inline int GetCand();
	inline void GoCand() {
		field[dig] -= cell_z3x[cell];
		// kill other digs in cell
		for (int i = 0; i < 9; i++)if (i != dig)
			field[i].Clear_c(cell);
		ass.Set_c(cell);
		dass[dig].Set_c(cell);
	}
	inline void NextBiv();
}spbiv[80];// max is cells to assign
void SLGSPOTBIV::Init() {
	memset(this, 0, sizeof spbiv[0]);
	memcpy(field, slgxybiv.lfield, sizeof field);
	sb = &s_b324[tsbiv[0]];
}
inline int SLGSPOTBIV::GetCand() {// next candidate if any free
	while (ibiv<2) {
		cell = (ibiv) ? sb->c2 : sb->c1;
		dig = (ibiv++) ? sb->d2 : sb->d1;
		if (ass.On_c(cell)) continue;
		if (field[dig].On_c(cell)) return 0;
	}
	return 1;
}
void SLGSPOTBIV::NextBiv() {
	isb = (this - 1)->isb;
	while (++isb < ntsbiv) {
		sb = &s_b324[tsbiv[isb]];
		register int c1 = sb->c1, c2 = sb->c2;
		if (c1 == c2) {// cell  bi value
			if (ass.On_c(c1)) continue;
			if (field[sb->d1].On_c(c1)) { ibiv = 0; return; }
			if (field[sb->d2].On_c(c1)) { ibiv = 1; return; }
			//cout << cell_names[c1] << "locked ispot " << ispot << endl;
			ibiv = 2; return; // locked 
		}
		int a = ass.On_c(c1), b = ass.On_c(c2);
		int da = dass[sb->d1].On_c(c1), db = dass[sb->d2].On_c(c2);
		if (a & da || b & db) continue; // assigned 
		if (a & b) {// both cells assigned 
			if(da|db)	continue;// one is assumed assigned to check
			//cout << "dlock ispot " << ispot ; sb->Out();
			ibiv = 2; return; // locked 
		}
		if( (!a) && field[sb->d1].On_c(c1)) {ibiv=0;return;}
		if ((!b) && field[sb->d2].On_c(c2)) { ibiv = 1; return; }
		//cout << "dlock ispot " << ispot ; sb->Out();
		ibiv = 2; return; // locked
	}
}
int SLG::Expand_Biv(int modeserate) {
	SLGSPOTBIV* s=spbiv, * sp;
	s->Init(); 
	while (1) {
		if (s->GetCand()) {// end of bi values
			if (s->ispot) { s--; continue; }
			return Clean(modeserate);
		}
		sp = s; s++;// skip to next spot
		*s = *sp; s->ispot++; s->GoCand();
		s->NextBiv();
		if (s->isb >= ntsbiv) {// one sol
			/*
			cout << "sol ";
			for (int i = 0; i <= s->ispot ; i++)
				cout << spbiv[i].dig + 1 << cell_names[spbiv[i].cell] << " ";
			cout << endl;
			for (int i = 0; i < 9; i++) {
				char ws[82]; ws[81] = 0;
				BF128 w = s->field[i];
				if (w.isNotEmpty())
					cout << w.String3X(ws) << " f dig " << i + 1
					<< " " << w.Count96() << endl;
			}
			*/
			NewSol(s->field);	s--;
		}
	}
}
//======================= multi floors
struct SPOTMULF {
	int pdigits, cell, dig, ispot;
	inline void Nextd() {
		bitscanforward(dig, pdigits);
		pdigits ^= 1 << dig;
	}
}spmf[80];
int ctlgob, ctlgoc;
struct MULTIF {
	BF128 mfield,mfieldin,massigned,
		dm_or,dm_and,dmo[9];
	int known[27]; //  27 units 9 digits
	int td[9],ntd, // list of digits
		ta[27], nta,// list of cells with only digits
		tb[64], ntb;// other cells of the field
	SOLV81  sv,sv2,svt[20];
	int digs,digmulbf, digmul; // digit used for multi floors out (9 bits field)

	BF128 lfield[9], orf[9], allcells, cellslinks;
	//============================ list of sets/links
	BF128 tsd[243], tld[243];
	int tsc[80], * tcl, ntsc, ntlc, ntsd, ntld; // digit used for multi floors out (9 bits field)
	BF128 dsets[240], * tdl; // digits sets/lnks
	int dig1;// digit if one floor or dummy digit multi floors
	//=============================== process
	void Cset(int c, int d) {
		register int* rcb = tcellsrcb3[c], bit = 1 << d,i;
		for (i = 0; i < 3; i++) known[rcb[i]] |= bit; 
	}
	void Creset(int c, int d) {
		register int* rcb = tcellsrcb3[c], bit =~( 1 << d),i;
		for ( i = 0; i < 3; i++)	known[rcb[i]] &= bit;
	}	
	inline int GetFree(int  c ){
		int* rcb = tcellsrcb3[c],
			k= known[rcb[0]]| known[rcb[1]] | known[rcb[2]];
		return (digs & ~k);
	}
	void OneSol(SOLV81& s) {
		BF128 w; w.SetAll_0();
		for (int i = 0; i < 9; i++) if (digs & (1 << i)) {
			w |= s.dm[i];
			dmo[i] |= s.dm[i];
		}
		dm_and &= w;
		dm_or |= w;
	}
	void PrintSol1(int pm=0) {
		char ws[82]; ws[81] = 0;
		cout << ctlgoc << " one sol ";
		for (int i = 0; i < ntb; i++) {
			SPOTMULF& sw = spmf[i];
			cout << sw.dig + 1 << "." << sw.cell + 1 << "  ";
		}
		cout << endl;
		BF128 w; w.SetAll_0();
		cout << Char9out(digs) << " psol1 for digs" << endl;
		for (int i = 0; i < 9; i++) if (digs & (1 << i)) {
			w |= sv2.dm[i];
			cout << sv2.dm[i].String3X(ws) << " dm d=" <<i+1<< endl;
		}
		cout << mfieldin.String3X(ws) << " fin" << endl;
		cout << (mfieldin & w).String3X(ws) << " in" << endl;
		if(pm)	sv2.ImageMulti(digs, digmulbf, 0);

	}
	void Go(int dbf);
	void GoB();// cells un assigned  no extra digit 
	void GoC();// cells un assigned with extra digit 

}mif;
void MULTIF::Go(int dbf) {
	cout <<Char9out(dbf)<< " go for digs"<<endl;	
	ctlgob = ctlgoc = 0;
	char ws[82];
	digs = dbf;
	digmulbf = 0x1ff ^ dbf;
	bitscanforward(digmul, digmulbf);
	digmulbf = 1 << digmul;
	sv = solve.sv81w;
	dm_or.SetAll_0(); dm_and.SetAll_1();
	memset(dmo, 0, sizeof dmo);
	//================ init fields
	ntd = nta = ntb = 0;
	mfield.SetAll_0(); mfieldin = mfield;
	for (int i = 0; i < 9; i++) {
		if (dbf & ((1 << i))) {
			mfield |= sv.dm[i];
			td[ntd++] = i;
		}
		else mfieldin |= sv.dm[i];
	}
	mfieldin = mfield - mfieldin;// cells must be assigned
	massigned=mfield- sv.unsolved_cells;
	mfieldin -= massigned;
	if(1){// cout fields
		cout << mfield.String3X(ws) << " field" << endl;
		cout << mfieldin.String3X(ws) << " in" << endl;
		cout << massigned.String3X(ws) << " assigned" << endl;
	}
	//============ setup digit sets status initial assigned
	{
		memset(known, 0, sizeof known);
		nta=massigned.Table3X27(ta);
		ntb = mfieldin.Table3X27(tb);
		cout << "nta=" << nta << endl;
		for (int ia = 0; ia < nta; ia++) {// assigned cells
			int c = ta[ia];
			for (int id = 0; id < ntd; id++) {
				int d = td[id];
				if (sv.dm[d].On_c(c)) {
					Cset(c, d);
					break;
				}
			}
		}
	}

	if(0)for (int i = 0; i < 27; i++)  
			cout << i << " " << Char9out(known[i])<<endl;
		 
	
	if (ntb) {
		cout << "build all in house perms" << endl;	
		GoB();
		cout << mfield.String3X(ws) << " field" << endl;
		cout << dm_or.String3X(ws) << " or  " << endl;
		cout << dm_and.String3X(ws) << " and  " << endl<<endl;
		BF128 wk= (dm_and & (mfield - mfieldin)) & sv.unsolved_cells;
		cout << wk.String3X(ws) << " X to kill" << endl;
		cout << (mfield-dm_or).String3X(ws) << " never touched   " << endl<<endl;
		cout << " per digit" << endl;
		for (int i = 0; i < 9; i++) if (digs & (1 << i)) {
			BF128 w=sv.dm[i]- dmo[i];
			if(w.isNotEmpty())
				cout << w.String3X(ws) << " not used digit   "<<i+1 << endl;

		}

	}
	else {
		cout << " no in house go to others" << endl;
	}
	
	//ntsc = ntsd = ntlc = ntld = 0;
	//svl.InitSlg(g);
}
void MULTIF::GoB() {	
	cout << Char9out(digs) << " gob for digs" << endl;
	SPOTMULF* s, * sp;
	memset(spmf, 0, sizeof spmf[0]);
	s = spmf; s->cell = tb[0];
	s->pdigits = GetFree(tb[0]);
	while (1) {
		if (!s->pdigits) {// end of cell
			if (s->ispot) {// reset back 
				s--; 	Creset(s->cell, s->dig);
				continue; 		}
			return;// CleanMult();
		}
		s->Nextd();	Cset(s->cell, s->dig);
		sp = s; s++;// skip to next spot
		*s = *sp; s->ispot++;;
		if (s->ispot == ntb) {// one sol			
			// assign and print the status 
			sv2 = sv;
			for (int i = 0; i < ntb; i++) {
				SPOTMULF& sw = spmf[i];
				sv2.Assign(sw.dig, sw.cell);
			}
			GoC();
			//sv2.ImageMulti(digs, digmulbf, 0);

			//NewSol(s->field);	
			s--; 
			Creset(s->cell, s->dig);
			continue;
		}
		s->cell = tb[s->ispot];
		s->pdigits = GetFree(s->cell);
	}

}
// GoC  one sol in field to "solve" 

int SOLV81::GetMinMF(int& f, int& unit, int& digit) {

	int ncells = 100;
	int iret = 0;
	for (int id = 0; id < 9; id++) {
		if (!(f & (1 << id))) continue; //not a floor digit
		BF128 wd = dm[id],wdu=wd&unsolved_cells;
		if (wdu.isEmpty()) {
			if (wd.Count96() == 9) { f ^= (1 << id); continue; }
			else return -1;// dead branch
		}
		for (int iu = 0; iu < 27; iu++) {
			BF128 wu = units3xBM[iu], wud = wu & wd;
			int nn = wud.Count();
			if (nn == 0) return -1; // dead branch
			if (nn == 1) continue; // assigned 
			if (nn < ncells) {
				unit = iu; digit = id;
				if (nn == 2)return 0; // nothing smaller
			}			
		}
	}
	return (ncells==100);// solved no pair 
}

struct SPOTMULFC {
	BF128 c81;// cells for digit
	int floors, cell, dig, ispot;
	inline int Nextd() {
		cell = c81.getFirstCell();
		if (cell >= 0) c81.Clear_c(cell);
		return cell;
	}
	int GetMin() {
		SOLV81& mys = mif.svt[ispot];
		//mys.ImageMulti(floors, 2);
		int unit, 
			ir = mys.GetMinMF(floors, unit, dig);
		if (!ir) { 	c81 = units3xBM[unit];
			c81 &= mys.dm[dig];
			//cout << ispot << " unit " << unit + 1 << " digit " << dig + 1 	<< endl;
		}
		//else {	cout << ir << "  retour getmin" << endl;}
		return ir;
	}
	void AssignInNextSpot() {
		SPOTMULFC* ns = this + 1;
		*ns = *this; ns->ispot++;
		mif.svt[ispot + 1] = mif.svt[ispot];
		mif.svt[ispot + 1].Assign(dig, cell);
	}
}spmfc[80];
void MULTIF::GoC() {
	//cout << Char9out(digs) << " goc for digs" << endl;
	{	int ir;// solve singles 		
		while ((ir = sv2.DoLastInUnitMF(digs)) > 0);
		if (ir < 0)  return;// no sol
	}
	//if (ctlgoc++>50)	return;
	//PrintSol1(1);// print sol with pm	
	// start guess on smallest count 
	SPOTMULFC* s;
	memset(spmfc, 0, sizeof spmfc[0]);	
	spmfc[0].floors = digs;
	svt[0] = sv2;
	int irc = spmfc[0].GetMin();
	if (irc) {// locked or solved
		if (irc < 0) { cout << " locked" << endl; return; } // locked 
		//cout << " solved" << endl;
		OneSol(svt[0]);		return;
	}
	// start in spmfc[0] 
	register int cspot = 0;
	s = spmfc;
	while (1) {
		if (s->Nextd()<0) {// end of cells

			if (s->ispot) {	s--; cspot--;continue;}
			return;	
		}
		//cout << cspot << " ass " << s->dig + 1 << " c " << s->cell + 1 << endl;
		//if (cspot > 2) continue;
		s->AssignInNextSpot();	s++; cspot++;
		{
			int ir;// solve singles
			while ((ir = svt[cspot].DoLastInUnitMF(s->floors)) > 0);
			if (ir < 0) {
				//cout << "locked singles" << endl;
				s--; cspot--; continue; }// no sol
		}
		int irc = s->GetMin();
		if (irc) {// locked or solved
			if (irc > 0) {
				//cout << " solved" << endl;
				OneSol(svt[cspot]);
			}
			s--; cspot--; continue;
		}

	}

}
