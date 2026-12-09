#pragma once
/*
general view on sets planned to simplify and speed up the code
count unsolved cells  per unit 27 units number of cells
count per set containing ccm[10]

uchar u_count [27];   int u_last u_locked  
BF384 s_unsolved[10]; 
init u_count [27]=9; u_last 0 s_unsolved  12xBIT_SET_27;

assign set d,c 
tcellsrcb3[81][3]; 
	count-1 if <2  u_last ou u_locked 
	les quatre passent en assign 
	on a Clear cell/digits donc clear 

TABles describing sets biv next bivs <<<<<<<<<

CDNBV 729 for each active cand, attached biv values
S_B 324   for each set bi value, 2 cands (nbv attached)
S_D 243   digit sets status
S_C 81    cell set status

DM9 cd_biv,cd_nobib  have or not links to bi values 9x128 for 9x81

*/

//========================================= solve status
struct SOLV81 {
	BF384 s_uns[10], sr_uns[10],
		s_all, s_uns23, s_uns24, s_uns5m, s_unsall;
	DM9 cd_active,cd_biv, cd_nobiv;
	BF128 unsolved_cells,unsdiag,null_cells,
		dm[9],// digits maps
		ccm[9]; // cells map for count 'n'
	BF128 dmd[9]; // diag view 
	int* g0; // solution given by check brute force
	uint32_t cells[81]; // digits status
	int loop,bug;
	//______  working area and sub calls for assign
	BF128 aseen;// bit field of seen cells 
	int ad, ac,// digit cell to process
		* ats,// pointer to 20 seen cells (same as aseen
		* atrcb;// 3 sets of ac
	inline int  Assign_a(int d,int c);// check  and init working 
	inline void Assign_b_cell_set();// all sets to assign
	//============ singles to the end and back doors
	void Init(int* g);
	void InitSukaku();
	void Idiag() {
		unsdiag.Diag3x27(unsolved_cells);
		for (int i = 0; i < 9; i++)
			dmd[i].Diag3x27(dm[i]);
	}
	void InitSlg(int* g);
	int Assign(int dig, int cell);
	int Clear(int dig, int cell);
	void Clean(int dig, BF128& c);
	void CleanDiag(int dig, BF128& c);
	inline void CleanBand(int d, int ib, int b) {
		BF128 w; w.SetAll_0();
		w.bf.u32[ib] = b;
		Clean(d, w);
	}
	inline void CleanBandDiag(int d, int ib, int b) {
		BF128 w,x; w.SetAll_0();
		w.bf.u32[ib] = b;
		x.Diag3x27(w);
		Clean(d, x);
	}	
	void CleanCell(int cell, int digs);
	int GetUnitFloors(int iu, int n);
	inline int GetFloors(BF384& s, int u);
	int  GoSudoku(char* puz);

	int BuildSetSeqLast(int mode);
	void R10LastInUnit();
	int R12LastInBox();
	int R15LastInRC();
	int R17();// locked in box  clearing row/col 
	inline void Build_sunscum();
	int R20();// hidden pair, hidden fix
	int R23();// single in cell 
	int R25();// Hidden triplet, fix 
	void BuildBiv();
	int R_C_Fix(BF128 f, int id, int ib, int rc, int diag);
	int R26_28(); // locked in box, RC 
	int R26();    // locked in box  
	int R28();    // locked in RC 
	int R30U(int iu);// one unit NakedPair
	int R30();// NakedPair  

	int  DoSingles();
	void DoLastInCell();
	void DoLastInUnit();
	int R32D(int d); // one digit
	int R32();// XWing 
	int R34U(int iu);// HiddenPair 
	int R34();// HiddenPair 
	int R36U(int iu);// one unit Naked_triplet
	int R36();// Naked_triplet 
	int R38D(int d, int diag); // one digit
	int R38();// swordfish 
	int R40U(int iu);// one unit hidden_triplet
	int R40();// HiddenTriplet 

	int R42();//XY Wing AIC 3 cells3 (ychain)
	int R44BS(int ibs);// band XYZ Wing  
	int R44();// XYZ Wing  
	int R50U(int iu);// one unit Naked_quad
	int R50();// Naked_quad 
	int R52D(int d, int diag); // one digit
	int R52();// Jellyfish 
	int R54U(int iu);// one unit hidden_quad
	int R54();// HiddenQuad  
	int BugCheck(BF128& m, int v);
	int BugNakedPair(BF128& m, int unit,int v);
	int BugNakedTriplet(BF128& m, int unit, int v);
	int BugNakedTripletB(BF128& m, int unit, int v);
	int BugNakedQuad(BF128& m, int unit, int v);
	int BugNakedQuadB(BF128& m, int unit, int v);
	int BugNakedQuadC(BF128& m, int unit, int v);
	int BugNaked5A(BF128& m, int unit, int v);
	int BugNaked5B(BF128& m, int unit, int v);
	int DoEr56();// BUG s 56 to 61
	int DoEr62();//aligned pair	
	void BuildBiv_Cdnbv_c();
	int Er6x();
	int DoEr6xD(int d, int r);// one digit with elims 
	int DoEr6x(int rat);// X cycle X chains
	int R6ycy(int rat);// y cycle  
	int R6ych(int rat);// y chains  
	void BuildBiv_Cdnbv();
	void BuildCdElim729();
	int R70();// init xy chains  and look for ER70
	//aligned triplet see ser62
	int DoEr75X();//Nishio
	//int DoEr80();//multichains
	//int DoER85();// dynamic chains
	//int DoER85_TE_1_2(SOLV81&o,int d,int c);
	//int DoER85LastInTE();

/*
AIC_X_cycle=65,
	Forcing_ChainX=66,          ///<  at least 6.6 6.7 f(length)
	AIC_XY=70,
	AlignedTripletExclusion=75 ,
	NishioForcingChain=75 ,
	MultipleForcingChain=80,
*/
	int  DoSinglesTE();
	int DoLastInCellTE();
	int DoLastInUnitTE();
	int IsPossibleTridagon();

	//==== multi floors
	int DoLastInUnitMF(int f); 
	int GetMinMF(int& f, int& unit, int& digit);
	// check if valid
	int Conflict() {
		for(int i=0;i<81;i++)	if (!cells[i]) {
				cout << " cell empty " << i+1 << endl;
				return 1;

			}
		for (int iu = 0; iu < 27; iu++) {
			BF128 wu = units3xBM[iu];
			for (int id = 0; id < 9; id++) {
				if ((wu & dm[id]).isEmpty()) {
					cout <<"unit "<<iu+1 <<" empty for digit " << id+1 << endl;
					return 1;
				}
			}
		}
		return 0;
	}


	void ImageCandidats(int known = 1);
	void ImageCandidatsShort(); 
	void ImageOne(int dig,int known = 1);
	void ImageMulti(int digs,int dummy, int known = 1);

	void Dump();

}sW;
