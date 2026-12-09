#pragma once


int cptgoaic = 0;

struct XYELIM {
	int ntot,stopifelim,ispotloop,killed,// elim belongs to a bi value
		netbivcands,// same as ntot at the end count of bivcands
		ce_d,ce_c,// cand digit cell
		tcb[20], ntcb,		// cells bivalues
		td0[9], ntd0,// digit biv in cell
		tdbs[20], ntdbs;// digit starts seen
	CAND celim;
	BIVCANDS  etbivcands[30];
	inline void Init(CAND cd) {	celim = cd; ce_d = cd.Digit(); ce_c = cd.Cell();	}
	inline void Add0(int dd){ td0[ntd0++] = dd; }
	inline void Add(BF128 wdn, BF128 wcsd) {
		ntdbs = wdn.Table3X27(tdbs);// starts digit bi values
		ntcb = wcsd.Table3X27(tcb);// starts cells bi values
		ntot = ntd0 + ntdbs + ntcb;
	}
	void Status() {
		cout << "for elim " << ce_d + 1 << cell_names[ce_c] << "tot starts "
			<< ntot << " in cell " << ntd0 << " dig biv " << ntdbs << " cell biv " << ntcb
			<< " stopifelim " << stopifelim << endl;
		if (1) {
			int d1, c1, d2, c2;
			for (int i = 0; i < netbivcands; i++) {
				etbivcands[i].Get(d1, c1, d2, c2);
				cout << d1 + 1 << cell_names[c1] << "-" << d2 + 1 << cell_names[c2] << " ";
			}
			cout<< endl;
		}
		}

}txyelim[50],xyew;

struct XYBIV {// sets links group for bi values
	struct SDB {
		BF128 dbf;
		int digit, unit, c1, c2;
		int Set(BF128& bf, int d, int iu) {
			dbf = bf; digit = d, unit = iu;
			c1 = dbf.getFirstCell(); c2 = dbf.getLastCell();
			if (iu < 18) return 1;
			// check redundancy
			int uus = tcellsrcb[c1] & tcellsrcb[c2];
			if ((uus != (1 << iu)) )return 0;// redundant
			return 1;
		}
		void Out1() {
			cout << digit + 1 << " " << cell_names[c1] << " "
				<< cell_names[c2] << endl;
		}
	}sdb[200];
	struct XYS {
		DM9 cdpm;
		BF128 used_cells;// check for no loop
		CAND cand1, cand2;
		int ispot;
		void Init(XYS& o) {
			*this = o;	ispot++;
			cdpm.Add(cand1); cdpm.Add(cand2);
		}
		void DoStep();
		int DoNewDC(int d, int c);// new digit in cell not biv
		inline int DoNewD(int d, BF128 w);// new digit biv
		inline int DoNewDcom(int da, int ca );// new digit bivalue after first
		inline int DoNewC(int d, BF128 w);// nex cell biv

	 }xys[21];

	struct CSPOT {
		BF128 ass;// 
		uint32_t ufree[9]; // free units for digit init to all 1 
		int ispot,cell, tdig[2],idig , dig;
		char vass[81];
		void Init();
		void SetSpot(int c,int i);
		int GetNextd() {
			if (idig > 1) return 1;
			dig = tdig[idig++];
			register int a= tcellsrcb[cell],
				b=a& ufree[dig]; 
			if(a!=b)return GetNextd();
			vass[cell] = dig;
			ass.Set_c(cell);
			// setup next
			CSPOT* sn = this + 1;
			memcpy(sn->ufree, ufree, sizeof ufree);
			memcpy(sn->vass,vass, 81);
			sn->ass = ass;
			sn->ufree[dig] &= ~a;
			sn->idig = 0;
			return 0;
		}
		void Out1(int cpt=0) {
			cout << cpt << " got a valid csets" << endl;
			NameBf128List("cells", ass);
			cout << "digs  ";
			for (int i = 0; i < 81; i++) {
				int d = vass[i];
				if (d < 10)cout << d + 1 << "    ";
			}
			cout<< endl;
		}
	}cspot[60];	// cells sets 
	struct DSPOT {
		BF128 ass, dcells;  
		uint32_t ufree[9]; // free units for digit init to all 1 
		int ispot, dig, tcell[2], icell, cell;
		void Init(SDB& sa, int i) {
			ispot = i;
			tcell[0] = sa.c1; tcell[1] = sa.c2;
			dig = sa.digit;
			dcells = sa.dbf;
		}
		char vass[81];
		void Init(CSPOT & sc) {
			ass = sc.ass;
			memcpy(vass, sc.vass, 81);
			memcpy(ufree, sc.ufree, sizeof ufree);
			icell = 0;
		}
		int GetNextCell();
		void Assign(int c ) {
			//cout << ispot << "assign dspot " << dig + 1 << cell_names[c ] << endl;
			cell = c;
		}
		void Next() {
			DSPOT* sp = this - 1;
			ass = sp->ass;
			memcpy(vass, sp->vass, 81);
			memcpy(ufree, sp->ufree, sizeof ufree);
			int c = sp->cell;
			if (c >= 0) {
				ufree[sp->dig] &= ~tcellsrcb[c];
				ass.Set_c(sp->cell);
				vass[c] = sp->dig;
			}
			icell = 0;
		}
		void Out1(int cpt = 0) {
			NameBf128List("cells", ass);
			cout << "digs  ";
			for (int i = 0; i < 81; i++) {
				int d = vass[i];
				if (d < 10)cout << d + 1 << "    ";
			}
			cout << endl;
		}
		void OutFree() {
			cout << "free status" << endl;
			for (int i = 0; i < 9; i++)
				cout << Char27out(ufree[i]) << " dig "<< i + 1 << endl;
		}
	}dspot[200];
	BF384 pmbbs_active;// active bbiv sets (init)
	BF128 csets,cset_d[9] ,dig_m ,
		dig_nodes_all[9], dig_nodes[9];
	BF128 dlast[9], dsingle[9];// end AIC one biv node
	BF128 all_target_cells;
	int nsdb, ncsets,sdb_index[10];
	int itbiv;
	int w_set, w_dig, w_un;// studied set
	int iret, stopifelim, // if elim, assign expected
		xy_digits_to_ignore,//no link to other digits
		elimdone,myelimdone,// elim seen for one elim
		rating,dtarget,ctarget,
		edebug,index_all_targets;
	//============================ list of sets/links
	DM9 clean_elims;
	BF128 lfield[9], orf[9], andf[9], allcells, cellslinks;
	BF128 rclean1[9];// back clean in serate mode 

	SOLV81  sv,*p,*pr;	
	//=============== elim and error starts
	uint64_t tpairs[100]; int ntpairs;
	CAND cand_elim;
	BIVCANDS bc1, bc2;
	int celim_d, celim_c,ielim,ielim_last;
	int i2,// choices for the 2 starts
		tcb[20], ntcb,		// cells bivalues
		td0[9], ntd0,// digit biv in cell
		tdbs[20], ntdbs;// digit starts seen
	CAND st_cand1, st_cand2;
	int st_d1, st_c1, st_d2, st_c2, end_d1, end_c1, end_d2, end_c2;
	// expand control and elims to table
	int exp_rat, new_quick_rat,exp_loop_chain,
		exp_lim, exp_lim_e, 
		nexp_telims,nexp_gotelims,ntxyelim;
	CAND exp_telims[50],exp_gotelims[50];
//======================
	XYBIV();
	void AddClink(BF128 *bfd, int c, int d) {
		int v = p->cells[c] & ~(1 << d),dig;
		while (v) {
			bitscanforward(dig, v);
			v ^= 1 << dig;
			bfd[dig].Set_c(c);
		}
	}
	int IsNotBiv(int d, int c1, int c2) {
		// must be bi value in unit
		int units = tcellsrcb[c1] & tcellsrcb[c2], ua, ub;
		bitscanforward(ua, units); bitscanreverse(ub, units);
		int na = (pr->dm[d] & units3xBM[ua]).Count96(),
			nb = (pr->dm[d] & units3xBM[ub]).Count96();
		if (na != 2 && nb != 2) return 1;
		return 0;
	}
	BF128 GetBiv(int d, int c) {
		BF128 w,wd=pr->dm[d]&cell_z3x[c]; 
		w.SetAll_0();
		for (int i = 0; i < 3; i++) {
			int u = tcellsrcb3[c][i];
			BF128 wdu = wd & units3xBM[u];
			if (wdu.Count96() == 1) w |= wdu;
		}
		return w;
	}

	void LoopElimLink(int wi324a, int wi324b);// link 2 AIC steps
	inline void PrintElim(int ispot, BIVCANDS we);
	int R7XLoop(int rat, int depth,int dmin);  // xy Loop elim using AIC engine
	int R7XChain(int rat, int depth, int dmin); // xy Chain elim using AIC engine
	int R70();  int R71HL(); 
	void Er71B(int cpt);// after a valid perm for cells 

	int Er7x();// after all perms done
	int Er7xmode(int mode);//  given search case
	int Er7xmodeGo();//  given search case

	int Er7xStarts();// find all starts keep if >=2
	int Er7awloop(); //pot loop start  

	int Er7aw(); // all starts  
	void DoElims(int ispot, BIVCANDS we);
	void DoElims_Loop(int ispot, BIVCANDS we);
	void Seefielim(CAND a, CAND b);
	void ClearInLoop(int d, int c);
	void NewSol(char* zs,int cpt=0) {
		BF128 wor[9]; memset(wor,0,sizeof wor);
		for (int i = 0; i < 81; i++) {
			int d = zs[i];		if (d > 8)continue;
			AddClink(wor, i, d);// cell killed
			wor[d] |= cell_z3x[i];
		}

		for (int i = 0; i < 9; i++) {
			orf[i] |= lfield[i] & wor[i];
			andf[i]&= wor[i];
		}
	}
	int Elims() {
		int aig = 0;
		for (int i = 0; i < 9; i++) {
			if (andf[i].isNotEmpty()) {
				aig = 1;
			}
		}		
		return  aig;
	}
	int GetTcand(BF128 * o,CAND* t) {
		register int n = 0, c;
		CAND cd;
		for (int i = 0; i < 9; i++) {
			BF128 w = o[i]; if (w.isEmpty())continue;
			while ((c = w.getFirstCell())>=0) {
				w.Clear_c(c);
				cd.Set(i, c); 
				if(n<50)t[n++] = cd;

			}
		}
		return n;
	}

	void StatusBiv();
}xybiv;
XYBIV::XYBIV() {
	p = &solve.sv81w;// current status
	pr= &solve.svr;// status start of a step
}
void XYBIV::StatusBiv() {
	cout << "cset dig nodes status" << endl;
	NameBf128List("csets", csets);
	NameBf128List("dig_m", dig_m);
	char ld[5] = { 'd',' ',' ',0 };
	for (int i = 0; i < 9; i++) if (cset_d[i].isNotEmpty()) {
		ld[2] = i + '1'; NameBf128List(ld, cset_d[i]);
	}
	cout << "dig nodes" << endl;
	for (int i = 0; i < 9; i++) if (dig_nodes[i].isNotEmpty()) {
		ld[2] = i + '1'; NameBf128List(ld, dig_nodes[i]);

	}
	cout << "dig last" << endl;
	for (int i = 0; i < 9; i++) if (dlast[i].isNotEmpty()) {
		ld[2] = i + '1'; NameBf128List(ld, dlast[i]);

	}
	cout << "dig single" << endl;
	for (int i = 0; i < 9; i++) if (dsingle[i].isNotEmpty()) {
		ld[2] = i + '1'; NameBf128List(ld, dsingle[i]);

	}
	//pmbbs_active.Status();
	cout << "biv table from active status" << endl;
	for (int i = 0; i < 9; i++) {
		register int x = pmbbs_active.bf.u32[i], u;
		BF128 w = pr->dm[i];
		while (x) {
			bitscanforward(u, x); x ^= 1 << u;
			BI_VALUE& s = s_bix[27 * i + u];
			//s.Get(w, i, u);
			s.Out();
		}
	}
	for (int i = 9; i < 12; i++) {
		register int x = pmbbs_active.bf.u32[i], c,c0=27*(i-9);
		while (x) {
			bitscanforward(c, x); x ^= 1 << c;
			c += c0;
			BI_VALUE& sc = s_bix[243+c];
			sc.Out();
		}

	}


}

void XYBIV::CSPOT::Init() {
	memset(ufree, 255, sizeof ufree);
	memset(vass, 10, 81);
	ass.SetAll_0();
	idig = 0;
}
void XYBIV::CSPOT::SetSpot(int c,int i) {// c is a bi value
	ispot = i;
	cell = c;
	int digs = xybiv.pr->cells[c];
	bitscanforward(tdig[0], digs);
	bitscanreverse(tdig[1], digs);
	//cout << ispot << cell_names[c] << " " << tdig[0] + 1 << tdig[1] + 1 << endl;
}

//==================== XY R70x search 
/*
	// get sets cell and map per digit
	{
		csets = solve.sets.c2345[0];// set bi values
		pmbbs_active.SetCells(csets);

		for (int i = 9; i < 12; i++) {
			register int x = pmbbs_active.bf.u32[i], c, c0 = 27 * (i - 9);
			while (x) {
				bitscanforward(c, x); x ^= 1 << c;
				c += c0;
				BI_VALUE& sc = s_bix[243 + c];
				sc.SetCell(c, pr->cells[c]);
			}
		}


		for (int idig = 0; idig < 9; idig++)
			cset_d[idig] = csets & pr->dm[idig];
	}
	// get digits bi values as sets build sdb table
	{
		nsdb =sdb_index[0]= 0;
		memset(dig_nodes, 0, sizeof dig_nodes);
		memset(dsingle, 0, sizeof dsingle);
		for (int idig = 0; idig < 9; idig++) {
			DSETS& ds = solve.sets.ds[idig];
			register uint32_t ux = ds.d234m.bf.u32[0], u;// digit biv units
			pmbbs_active.SetDigit(idig, ux);
			//cout << Char27out(ux) << "  units biv for digit " << idig + 1 << endl;
			while (ux) {
				register SDB& s = sdb[nsdb];
				bitscanforward(u, ux);
				ux ^= 1 << u;// clear bit
				register BI_VALUE& b = s_bix[27 * idig + u];// bi_val desc
				BF128 y = ds.rcb[u];
				if (s.Set(y, idig, u)) 	nsdb++;
				if (!b.Set(y, idig, u)) { pmbbs_active.ClearDU(idig, u); continue; }
				dsingle[idig] |= dig_nodes[idig] & y;// find not single node
				dig_nodes[idig] |= y;
			}
			dsingle[idig] = dig_nodes[idig] - dsingle[idig];// adjust single nodes
			sdb_index[idig] = nsdb;
		}

	}
	ntsbiv = pmbbs_active.Table(tsbiv, 200);// maxi 200 biv
	// find attached biv cell1 cell2
	for (itbiv = 0; itbiv < ntsbiv; itbiv++) {
		w_set = tsbiv[itbiv];
		w_dig = w_set / 27;
		w_un = w_set - 27 * w_dig;
		//cout << " call get for ru  " << w_dig+1 << " " <<w_un+1 << endl;
		s_bix[w_set].GetNext();

	}*/
/* 70 rating
 a 70 rating is a loop made 
 sets  2 digits one cell
 links 2 digits one cell in pseudo square sequence 

  cset dlink dset clink dset dlink -> loop 
  elim can be in 
  dlink hitting cset+dset
  clink hiiting dset+dset

  potential elims has been seen using a SLG engine applied to all bi values


*/
/* loop elim link
link is end of first biv start of second biv wi is set+ way
*/
void XYBIV::LoopElimLink(int wi324a, int wi324b) {// link 2 AIC steps
	int v1w = wi324a & ~BWAY,v2w = wi324b & ~BWAY,
		w1 = wi324a & BWAY, w2 = wi324b & BWAY;
	S_B324& sb1 = s_b324[v1w], sb2 = s_b324[v2w];
	int c1 = sb1.WayGetEndC(w1), d1 = sb1.WayGetEndD(w1);
	int c2 = sb2.WayGetC(w2), d2 = sb2.WayGetD(w2);

	//sb1.OutAIC(w1); sb2.OutAIC(w2); cout << "do elim if d12 "<<d1+1<<d2+1 << endl;
	//return;
	if (c1 == c2) {// cell elim for not d1 d2
		int d,v = p->cells[c1]& ~((1 << d1) | (1 << d2));
		//cout << Char9out(v) << " v" << endl;
		while (v) {
			bitscanforward(d, v); v ^= (1 << d);
			p->Clear(d, c1);
		}
		return;
	}
	//cout << "clean digit set" << d1 + 1 << cell_names[c1] << cell_names[c2] << endl;
	// digit set 
	BF128 w = (p->dm[d1] & cell_z3x[c1]) & cell_z3x[c2];
	if (w.isNotEmpty())p->Clean(d1, w);
}
int XYBIV::R7XChain(int rat,int depth,int dmin) {// xychain rating rat
	//cout << "R7x chain  rat " << rat << " " << depth << dmin << endl;
	elimdone =  0;
	for (int ie = 0; ie < ncdtelim; ie++) {
		int e729 = cdtelim[ie], ec = e729 / 9, ed = e729 - 9 * ec;// 9*c+d
		int debug = 0;
		//if (solve.step == 15 && ed == 7 && ec == 3) debug = 1;
		myelimdone = 0;
		CDNBV729* cdbv = usecdx.SetA(e729); // Get attached biv 
		ntpairs = cdbv->GetPotChain(ed, ec, tpairs);
		if (debug)cout << "  elim  " << ed + 1 << cell_names[ec] << " ntp " << ntpairs << endl;
		for (int ip = 0; ip < ntpairs; ip++) {
			register uint64_t v = tpairs[ip];
			uint32_t v1 = (uint32_t)v, v2 = (uint32_t)(v >> 32),
				v1w = v1 & ~BWAY, v2w = v2 & ~BWAY,
				w1 = v1 & BWAY, w2 = v2 & BWAY;
			S_B324& sb1 = s_b324[v1w], sb2 = s_b324[v2w];
			if (debug) {	sb1.OutAIC(w1); sb2.OutAIC(w2); cout<< endl;	}
			int cs1 = sb1.WayGetC(w1), cs2 = sb2.WayGetC(w2);
			if(xyaicw.DoStep(v1, v2, depth, dmin,debug)) {// valid chain elim seen
#ifdef SEROUT
				cout<< depth << " " << xyaicw.ntback << " R71 chain elim  "
					<< ed + 1 << cell_names[ec] << " -> ";
				xyaicw.PrintBack(1);
#endif
				p->Clear(ed, ec);
				myelimdone = 1; elimdone = 1;
				break;// next elim
			}
		}// end pairs loop stop if new single
		if (p->s_uns[1].isNotEmpty()) {
			serate.SetRating(rat);		return 1;
		}
	}
	if (elimdone) {
		serate.SetRating(rat);		return 1;
	}
	return 0;
}
int XYBIV::R7XLoop(int rat, int depth, int dmin) {// xychain rating rat
	//cout << "R7x loop  rat " << rat << " " << depth << dmin << endl;
		elimdone =  0;
	for (int ie = 0; ie < ncdtelim; ie++) {
		int e729 = cdtelim[ie], ec = e729 / 9, ed = e729 - 9 * ec;// 9*c+d
		myelimdone = 0;
		CDNBV729* cdbv = usecdx.SetA(e729); // Get attached biv 
		ntpairs = cdbv->GetPotLoop(ed, ec, tpairs);
		//cout << " elim " << ed + 1 << cell_names[ec] << " ntpairs "<<ntpairs << endl;
		for (int ip = 0; ip < ntpairs; ip++) {
			register uint64_t v = tpairs[ip];
			uint32_t v1 = (uint32_t)v, v2 = (uint32_t)(v >> 32),
				v1w = v1 & ~BWAY, v2w = v2 & ~BWAY,
				w1 = v1 & BWAY, w2 = v2 & BWAY;
			S_B324& sb1 = s_b324[v1w], sb2 = s_b324[v2w];
			int ir,tbk[30];
			//sb1.OutAIC(w1); sb2.OutAIC(w2); cout << " search loop " << endl;
			if ((ir=xyaicw.DoStep(v1, v2, depth, dmin))) {// valid chain elim seen
#ifdef SEROUT
				cout << "R7x loop   " << " -> ";
				xyaicw.PrintBack(1);
#endif
				//p->ImageCandidatsShort();
				//cout << "R7x loop   " << " -> ";
				//xyaicw.PrintBack(1);
				memcpy(tbk, xyaicw.tback, 4 * ir);// work on a coyp of steps
				tbk[ir] = tbk[0];// last link 
				for (int il = 0; il < ir; il++) {
					LoopElimLink(tbk[il], tbk[il+1]);
				}				
				serate.SetRating(rat);
				//p->ImageCandidatsShort();
				return 1;// stop at first
			}
		}
	}
	return 0;
}


int  XYBIV::R70() {
	edebuggetn = 0;
	int debug = edebuggetn;
	sv = *p;
	if ( debug) 	cout << "XYBIV R70" << endl;
	
	pmbbs_active.SetAll_0();
	//====== uses results from the SLG engine  serate.isallbiv = IsAllBiv(1);
	if (debug)cout << ncdtelim << " potential elims  step " << solve.step << endl;
	elimdone = 0; clean_elims.Init();// no elim explained 
	usecdx.InitA();// init no cand ccnbv 
	for (int ie = 0; ie < ncdtelim; ie++) {
		int e729 = cdtelim[ie] ,ec=e729/9,ed=e729-9*ec;// 9*c+d
		//if (ed == 2 && ec== 36 )debug = 2; else debug = 0;
		CDNBV729* cdbv = usecdx.SetA(e729); // Get attached biv 
		if (debug) {
			cout<<e729 << " for elim " << ed + 1 << cell_names[ec];cdbv->OutTu();
		}
		ntpairs=cdbv->GetPotLoop(ed, ec, tpairs);
		if ( debug) 			cout << " getpotloop " << ntpairs << endl;
		for (int ip = 0; ip < ntpairs; ip++) {
			register uint64_t v = tpairs[ip];
			uint32_t v1 = (uint32_t)v, v2 = (uint32_t)(v>> 32),
				v1w=v1&~BWAY,v2w= v2 & ~BWAY,
				w1= v1 & BWAY, w2 = v2 & BWAY;
			S_B324& sb1 = s_b324[v1w], sb2 = s_b324[v2w];
			if (v1w > 242)continue;// min here one digit bi val
			if (v2w < 243) {// can be 2 digit biv same cell
				if (sb1.d1 == ed || sb2.d1 == ed || sb1.d1 == sb2.d1) continue;
				if (sb1.WayGetC(w1) != ec)continue;
				if (sb2.WayGetC(w2) != ec)continue;
				int cx1 = sb1.WayGetEndC(w1), cx2 = sb2.WayGetEndC(w2);
				// cx1 and cx2 must see the same cell bi value
				BF128 wc = ((pr->ccm[1] &cell_z3x[cx1]) & cell_z3x[cx2])&
					(pr->dm[sb1.d1]& pr->dm[sb2.d2]);
				if (wc.isEmpty()) continue;
				if (debug) {
					sb1.OutAIC(w1); sb2.OutAIC(w2); cout << " pair " << v1w << " " << v2w << endl;
					cout << "elim in cell seen " << endl;
					NameBf128List("R70 cells seen seen", wc);
					cout << "get third set way and do " << endl;
				}
				int cbiv = wc.getFirstCell(),// usually only one, the first is ok
					v3 = cbiv + 243;
				S_B324& sb3 = s_b324[v3];
				int w3 = (sb3.d1 == sb1.d1) ? 0 : BWAY;
#ifdef SEROUT
				cout << "R70 loop  ";
				sb1.OutAIC(w1); cout << "    ";
				sb3.OutAIC(w3); cout << "    ";
				sb2.OutAIC(w2 ^ BWAY);	cout << endl;
#endif			
				v2 ^= BWAY;// change the way for last step
				LoopElimLink(v1, v3); LoopElimLink(v3, v2); LoopElimLink(v2, v1);
				serate.SetRating(70);
				return 1;
			}
			// now one digit biv one cell biv RCB link 
			if (sb1.d1 != ed)continue;// want a digit set including elim as start
			//look for opposite cell share same digit biv two ways
			int csq = sb1.WayGetEndC(w1),dsq= sb2.WayGetEndD(w2);
			if (dsq == sb1.WayGetEndD(w1)) continue;// can not be same digit
			int vdsq = pr->cells[csq];
			if (!(vdsq & (1 << dsq))) continue; // must have the digit
			// pattern if we have a bivalue dsq hitting csq and seen by othe end
			if (debug) {
				cout << " tryr70 for";sb1.OutAIC(v1 & BWAY); cout << "    ";
				sb2.OutAIC(v2 & BWAY);cout << "ok if bi value " << dsq + 1 << endl;
			}
			CDNBV729 cdw;
			if (cdw.GetCD70(dsq, csq, sb2.c1)) {
				int v3 = cdw.ts[0];// third set
				int v3w = v3 & ~BWAY, w3 = v3 & BWAY;
				S_B324& sb3 = s_b324[v3w];
#ifdef SEROUT
				cout << "R70 loop  " ;
				sb1.OutAIC(w1); cout << "    ";
				sb3.OutAIC(w3); cout << "    ";
				sb2.OutAIC(w2 ^ BWAY);	cout << endl;
#endif			
				v2 ^= BWAY;// change the way for last step
				LoopElimLink(v1, v3); LoopElimLink(v3, v2); LoopElimLink(v2, v1);
				serate.SetRating(70);
				return 1;
			}
		}
	}
		
	return R71HL();// next is chain elimination 3 AICs
}
int ctl = 0;
int XYBIV::R71HL() {// xychain loop increasing depth
	if (R7XChain(71,2,2)) return 1;
	if (R7XLoop(71, 3, 3)) return 1;
	if (R7XChain(72,3, 3)) return 1;
	if (R7XLoop(72, 5, 5)) return 1;
	if (R7XChain(73, 5, 5)) return 1;
	if (R7XLoop (73, 7, 7)) return 1;
	if (R7XChain(74, 7, 7)) return 1;
	if (R7XLoop(74, 10, 3)) return 1;// not more for loops, chain should come shorter
	if (R7XChain(75, 10, 10)) return 1;
	if (R7XChain(75, 20, 20)) return 1;
	return 0;


}


int XYBIV::DSPOT::GetNextCell() {
	if (icell > 1) return 1;
	if (0) {
		cout << Char27out(ufree[dig]) << "dget  spot " << ispot
			<< " icell=" << icell << " " << cell_names[tcell[0]] << " " << cell_names[tcell[1]];
		NameBf128List(" dcells ", dcells);
	}
	cell = -1;//flag as  not assigned in this spot
	if (icell) {// assign second cell if valid
		icell++;
		register int r = tcellsrcb[tcell[1]];
		if ((r & ufree[dig]) != r)return 1;//closed for this spot
		Assign(tcell[1]); return 0;
	}
	BF128 w = dcells & ass;
	//NameBf128List(" dcells & ass ", w);
	//assign first if not hit 
	if ((dcells & ass).isEmpty()) {
		icell++;
		register int r = tcellsrcb[tcell[0]];
		if ((r & ufree[dig]) != r)return GetNextCell();
		Assign(tcell[0]); return 0;

	}
	// now hit once or twice see if ok ...
	icell = 2; //finished
	if ((dcells & ass) == dcells) {// 2 hits valid or dead
		if (vass[tcell[0]] == dig || vass[tcell[1]] == dig)
			return 0; else return 1;
	}
	// one hit if !ok assign the second
	int cellb = (dcells & ass).getFirstCell();

	if (vass[cellb] == dig) return 0;
	int cell2 = (tcell[0] == cellb) ? tcell[1] : tcell[0];
	//cout << cell_names[cell2] << " " << cell_names[cellb] << " " << cell_names[tcell[0]]
	//	<< " " << cell_names[tcell[1]] <<  endl;
	register int r = tcellsrcb[cell2];
	if ((r & ufree[dig]) != r)return 1;
	Assign(cell2); return 0;
}
void XYBIV::Er71B(int cpt) {
	CSPOT& s = cspot[ncsets];
	// find all valid dsets
	{
		DSPOT* sw = dspot;
		sw->Init(s);	//	sw->OutFree();
	iwsloop:
		if (sw->GetNextCell()) {
			if (sw == dspot) return ; // closed
			sw--; goto iwsloop;
		}
		(sw+1)->Next();
		if (sw->ispot >= (nsdb - 1)) {
			//cout << "newsol" << endl;
			NewSol((sw + 1)->vass,++ctl);
			goto iwsloop;// same spot
		}
		sw++; 
		goto iwsloop;
	}
}
//int xybivnst[5] = { 3,4,6,8, };//n pairs (ispot) 71 72 73 74 then 75

//============== after common 71 find aliminations
inline void XYBIV::PrintElim(int ispot, BIVCANDS we) {
#ifdef SEROUT
	xyew.Status();
	cout << serate.er << " target reached or exit ispot =" << ispot<< " "
		<< celim_d + 1 << cell_names[celim_c] << "   ";
	for (int i = 0; i < ispot; i++) {
		XYS& s = xys[i];
		cout << "~" << s.cand1.Out(cout1) << "+" << s.cand2.Out(cout2) << "  ";
	}
	int d1, c1, d2, c2;
	we.Get(d1, c1, d2, c2);
	cout << "~" << d2 + 1 << cell_names[c2] << "+" << d1 + 1 << cell_names[c1] 
		<< " nexp_gotelims=" << nexp_gotelims << endl;
#endif
}


int XYBIV::Er7xStarts() {	return 0;}
int XYBIV::Er7aw() {// all starts try a pair

	return 0;
}
int XYBIV::Er7x() {
	if (!Er7xStarts()|| (!ntxyelim) )return 0;
#ifdef SEROUT
	cout << "entry er7x rating  still there " << ntxyelim << endl;
#endif
	if (serate.er < 75) {
		new_quick_rat = 71; 
		if (serate.er > new_quick_rat)new_quick_rat = serate.er;
		while (new_quick_rat < 75) {
			if(Er7xmode(new_quick_rat)) return 1;
			new_quick_rat++;
		}
		if (Er7xmode(0)) return 1;
		return Er7xmode(7552);
	}
	new_quick_rat = 73; // rating is already 75 
	if (Er7xmode(0)) return 1;
	return Er7xmode(7552);
	if (Er7xmode(new_quick_rat)) return 1;

}
int XYBIV::Er7xmode(int mode) {
	//USHORT  steps[] = { 4, 6, 8, 12, 16, 24, 
	//int nst[5] = { 2,4,6,8,20 };//n pairs (ispot) 71 72 73 74 then 75
	//int erispot[7] = { 71,72,72,73,73,74,74 };// rating on ispot-2
	switch (mode) {
	case 71: {	exp_rat = 71; exp_lim = 2;	return Er7xmodeGo();	}
	case 72: {	exp_rat = 72; exp_lim = 3;	return Er7xmodeGo();	}
	case 73: { exp_rat = 73; exp_lim = 5;	return Er7xmodeGo(); }
	case 74: { exp_rat = 74; exp_lim = 7;	return Er7xmodeGo(); }
	case 753: {
		exp_rat = 73; exp_lim = 5;
		return Er7xmodeGo();
	}
	case 7552: {
		exp_rat = 75; exp_lim = 20;
		return Er7xmodeGo();
	}
	default: {
		exp_rat = 75; exp_lim = 9;
		return Er7xmodeGo();
	}
	}// end switch
}

int XYBIV::Er7awloop() {//  starts for a loop search
	if (xyew.killed) return 0;// safety shoul not be called
//#ifdef SEROUT
	//cout << "new loop quick rate  " << new_quick_rat 
	//	<< " "<<xyew.killed << " step" << solve.step << endl;
	//if (new_quick_rat == 71)xyew.Status();
//#endif
	exp_lim_e = exp_lim+1;// start with reached limit one more for loop(no elim in the path)
	celim_c = xyew.ce_c; celim_d = xyew.ce_d;
	cand_elim.Set(celim_d, celim_c);
	myelimdone = 0;
	for (int i1 = 0; i1 < xyew.netbivcands - 1; i1++) {
		bc1 = xyew.etbivcands[i1];
		bc1.Get(st_d1, st_c1, st_d2, st_c2);
		all_target_cells.SetAll_0();
		index_all_targets = i1 + 1;
		int n=0;		
		for (int i2 = index_all_targets; i2 < xyew.netbivcands; i2++) {
			bc2 = xyew.etbivcands[i2];
			bc2.Get(end_d1, end_c1, end_d2, end_c2);
			if (st_c1 == end_c1 && st_c1 == xyew.ce_c && st_d1 != end_d1) {
				all_target_cells.Set_c(end_c2);
				n++; continue;
			}
			if (st_d1 == end_d1 && st_c1 != end_c1) {
				int cunits = tcellsrcb[st_c1] & tcellsrcb[end_c1];
				if (cunits) {
					all_target_cells.Set_c(end_c2);
					n++;
				}
			}
		}
		{
			edebug =0;
#ifdef SEROUT
			cout << " start loop exp elim " << celim_d + 1 << cell_names[celim_c]
				<< " ~ " << st_d1 + 1 << cell_names[st_c1]
				<< "_" << st_d2 + 1 << cell_names[st_c2];
			NameBf128List(" to ... ", all_target_cells);
			
#endif

			XYS* s = xys;
			memset(xys, 0, sizeof xys[0]);
			s->cand1.Set(st_d1, st_c1);		s->cand2.Set(st_d2, st_c2);
			s->cdpm.Set(celim_d, celim_c);
			(++s)->DoStep();
			if (myelimdone) return 1;
		}
	}
	return 0;
}


int XYBIV::Er7xmodeGo() {	return 0;}




void XYBIV::DoElims(int ispot, BIVCANDS we){}
void XYBIV::DoElims_Loop(int ispot, BIVCANDS we){}
void XYBIV::Seefielim(CAND a, CAND b){}
void XYBIV::ClearInLoop(int d, int c) {}

//==============  AICs search
void XYBIV::XYS::DoStep() {}
inline int  XYBIV::XYS::DoNewDC(int d,int c) {	return 0;}
inline int  XYBIV::XYS::DoNewD(int d, BF128 w) {return 0;}
inline int  XYBIV::XYS::DoNewDcom(int da,int ca) {return 0;}
inline int XYBIV::XYS::DoNewC(int d,BF128 w) {return 0;}

//================== AIC search from biv a to biv b
// bivst .... biv end 
struct XYSPOT;
struct XYPC {// common search data
	int lime, setend, send_way,stop,length,debug;
	void Close(XYSPOT& s);
	int  Do(int biv1, int bic2, BF384& validbiv, int lim, int debuge);
}xypc;
struct XYSPOT {
	BF384 freesets;// next possible bi values to use 
	int ispot,myset,setway;
	void DoStep();
	void Go(int biv1, BF384& validbiv);// start in xyspot[0]
}xyspot[21];
void XYSPOT::DoStep() {
	if (xypc.stop)return;//finished	
	*this = *(this - 1); ispot++;
	freesets.Clear324(myset);
	if (xypc.debug) 	cout  << ispot <<" inset"<<myset   << endl;
	BI_VALUE& myb = s_bix[myset];	
	NEXTBIV& mynbv =(setway)? myb.nbv1:myb.nbv2;
	BF384& myl = mynbv.linksets;
	if (myl.On324(xypc.setend)) {// hit target  
		xypc.Close(*this);	return;	}
	// no hit on the target, take  next biv
	if (ispot > xypc.lime) return;
	for (int ia = 0; ia < mynbv.nts; ia++) {
		SET_SPLIT_SET_WAY(mynbv.ts[ia], myset, setway);
		if (setway != xypc.send_way) continue;
		if (freesets.On324(myset)) (this + 1)->DoStep();;
	}
}
void XYSPOT::Go(int biv1, BF384& validbiv) {
	ispot = 0; freesets = validbiv;
	SET_SPLIT_SET_WAY(biv1, myset, setway);
	if (xypc.debug) cout << " xyspotgo " << setway << "_" << myset << endl;
	(this + 1)->DoStep();
}

void XYPC::Close(XYSPOT& s) {
	if (length > s.ispot) {
		length = s.ispot;
		cout << "seen target ispot=" << s.ispot  << endl;;
		for (int i = 1; i <= s.ispot; i++) {
			XYSPOT& a = xyspot[i];
			s_bix[a.myset].OutAIC(a.setway);
			cout <<" -> ";
		}
		s_bix[setend].OutAIC(send_way);
		cout << endl;
	}
	if (length < 2)stop = 1;
}
int XYPC::Do(int biv1, int biv2, BF384& validbiv,int lim,int debuge) {
	SET_SPLIT_SET_WAY(biv2, setend, send_way);
	lime = lim; debug = debuge;
	length = 100; stop = 0;
	if (debug)cout << " xypc do lim " << lim 
	<< " end "<<send_way<<"_"<<setend << endl;
	xyspot[0].Go(biv1, validbiv);
	if (length < 100) return length; else return 0;
}

