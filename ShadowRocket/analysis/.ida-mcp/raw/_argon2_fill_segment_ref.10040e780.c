// _argon2_fill_segment_ref @ 0x10040e780
void __fastcall argon2_fill_segment_ref(__int64 a1, unsigned __int64 a2, unsigned __int8 a3)
{
  unsigned int v4; // w19
  unsigned int *v5; // x20
  unsigned __int64 v6; // x23
  int v7; // w27
  __int64 v8; // x24
  __int64 v9; // x28
  unsigned __int64 v10; // x9
  __int64 v11; // x9
  __int64 v12; // x22
  __int64 v13; // x24
  __int64 v14; // x25
  unsigned __int64 v15; // x28
  unsigned int v16; // w8
  unsigned int v17; // w24
  int v18; // w10
  int v19; // w8
  unsigned int v20; // w10
  unsigned __int64 v21; // x8
  __int64 v22; // x21
  __int64 *v23; // x10
  __int64 v24; // x11
  unsigned __int64 v25; // x10
  int v26; // w12
  int v27; // w12
  __int64 v28; // x9
  unsigned int v29; // w12
  int v30; // w12
  __int64 v31; // x25
  const void *v32; // x1
  __int64 i; // x8
  __int64 j; // x8
  _QWORD *v35; // x9
  __int64 v36; // x10
  __int64 v37; // x11
  __int64 v38; // x16
  __int64 v39; // x1
  __int64 v40; // t2
  __int64 v41; // x14
  __int64 v42; // x13
  __int64 v43; // t2
  __int64 v44; // x3
  __int64 v45; // x12
  __int64 v46; // x15
  __int64 v47; // x10
  __int64 v48; // x4
  __int64 v49; // t2
  __int64 v50; // x16
  __int64 v51; // x0
  __int64 v52; // x17
  __int64 v53; // x10
  __int64 v54; // x11
  __int64 v55; // x15
  __int64 v56; // x1
  __int64 v57; // x10
  __int64 v58; // x2
  __int64 v59; // x3
  __int64 v60; // x5
  __int64 v61; // x4
  __int64 v62; // x6
  __int64 v63; // t2
  __int64 v64; // x1
  __int64 v65; // x21
  __int64 v66; // x23
  __int64 v67; // t2
  __int64 v68; // x2
  __int64 v69; // x14
  __int64 v70; // x1
  __int64 v71; // t2
  __int64 v72; // x12
  __int64 v73; // x6
  __int64 v74; // x0
  __int64 v75; // x4
  __int64 v76; // t2
  __int64 v77; // x19
  __int64 v78; // x7
  __int64 v79; // x3
  __int64 v80; // x17
  __int64 v81; // x17
  __int64 v82; // x0
  __int64 v83; // x4
  __int64 v84; // x22
  __int64 v85; // x21
  __int64 v86; // x7
  __int64 v87; // x4
  __int64 v88; // x22
  __int64 v89; // x20
  __int64 v90; // t2
  __int64 v91; // x6
  __int64 v92; // x16
  __int64 v93; // t2
  __int64 v94; // x27
  __int64 v95; // x30
  __int64 v96; // x15
  __int64 v97; // x19
  __int64 v98; // t2
  __int64 v99; // x23
  __int64 v100; // x21
  __int64 v101; // x15
  __int64 v102; // x11
  __int64 v103; // t2
  __int64 v104; // x20
  __int64 v105; // x11
  __int64 v106; // x5
  __int64 v107; // x20
  __int64 v108; // x2
  __int64 v109; // x10
  __int64 v110; // t2
  __int64 v111; // x23
  __int64 v112; // x1
  __int64 v113; // x3
  __int64 v114; // t2
  __int64 v115; // x21
  __int64 v116; // x2
  __int64 v117; // x4
  __int64 v118; // t2
  __int64 v119; // x5
  __int64 v120; // x6
  __int64 v121; // x10
  __int64 v122; // x17
  __int64 v123; // x14
  __int64 v124; // t2
  __int64 v125; // x10
  __int64 v126; // x12
  __int64 v127; // x13
  __int64 v128; // t2
  __int64 v129; // x17
  __int64 v130; // x14
  __int64 v131; // x12
  __int64 k; // x8
  __int64 *v133; // x9
  __int64 v134; // x10
  __int64 v135; // x13
  __int64 v136; // x16
  __int64 v137; // x0
  __int64 v138; // t2
  __int64 v139; // x12
  __int64 v140; // x14
  __int64 v141; // t2
  __int64 v142; // x17
  __int64 v143; // x11
  __int64 v144; // x2
  __int64 v145; // x15
  __int64 v146; // x3
  __int64 v147; // x10
  __int64 v148; // t2
  __int64 v149; // x1
  __int64 v150; // x17
  __int64 v151; // x16
  __int64 v152; // x10
  __int64 v153; // x13
  __int64 v154; // x15
  __int64 v155; // x2
  __int64 v156; // x10
  __int64 v157; // x0
  __int64 v158; // x3
  __int64 v159; // x4
  __int64 v160; // x5
  __int64 v161; // x21
  __int64 v162; // x6
  __int64 v163; // t2
  __int64 v164; // x22
  __int64 v165; // x20
  __int64 v166; // x23
  __int64 v167; // x3
  __int64 v168; // t2
  __int64 v169; // x5
  __int64 v170; // x2
  __int64 v171; // x12
  __int64 v172; // t2
  __int64 v173; // x17
  __int64 v174; // x11
  __int64 v175; // x6
  __int64 v176; // x0
  __int64 v177; // x7
  __int64 v178; // t2
  __int64 v179; // x21
  __int64 v180; // x19
  __int64 v181; // x4
  __int64 v182; // x16
  __int64 v183; // x5
  __int64 v184; // x16
  __int64 v185; // x0
  __int64 v186; // x3
  __int64 v187; // x22
  __int64 v188; // x19
  __int64 v189; // x3
  __int64 v190; // x20
  __int64 v191; // x4
  __int64 v192; // x22
  __int64 v193; // x7
  __int64 v194; // t2
  __int64 v195; // x6
  __int64 v196; // x1
  __int64 v197; // t2
  __int64 v198; // x21
  __int64 v199; // x15
  __int64 v200; // x20
  __int64 v201; // x13
  __int64 v202; // x7
  __int64 v203; // x19
  __int64 v204; // x13
  __int64 v205; // t2
  __int64 v206; // x15
  __int64 v207; // x15
  __int64 v208; // x2
  __int64 v209; // x10
  __int64 v210; // t2
  __int64 v211; // x17
  __int64 v212; // x4
  __int64 v213; // x3
  __int64 v214; // t2
  __int64 v215; // x2
  __int64 v216; // x10
  __int64 v217; // x15
  __int64 v218; // x10
  __int64 v219; // x16
  __int64 v220; // x13
  __int64 v221; // t2
  __int64 v222; // x11
  __int64 v223; // x14
  __int64 v224; // x15
  __int64 v225; // x15
  __int64 v226; // x12
  __int64 v227; // x11
  __int64 v228; // x8
  int v229; // [xsp+Ch] [xbp-10B4h]
  unsigned __int64 v230; // [xsp+10h] [xbp-10B0h]
  unsigned int *v231; // [xsp+18h] [xbp-10A8h]
  unsigned int v232; // [xsp+20h] [xbp-10A0h]
  int v233; // [xsp+2Ch] [xbp-1094h]
  __int64 v234; // [xsp+30h] [xbp-1090h]
  int v235; // [xsp+3Ch] [xbp-1084h]
  int v236; // [xsp+50h] [xbp-1070h]
  _BOOL4 v237; // [xsp+58h] [xbp-1068h]
  char v238; // [xsp+5Ch] [xbp-1064h]
  _BYTE v239[1024]; // [xsp+60h] [xbp-1060h] BYREF
  _QWORD v240[128]; // [xsp+460h] [xbp-C60h] BYREF
  _BYTE __dst[1024]; // [xsp+860h] [xbp-860h] BYREF
  _QWORD __src[128]; // [xsp+C60h] [xbp-460h] BYREF

  if ( !a1 )
    return;
  v4 = a2;
  v5 = (unsigned int *)a1;
  v6 = HIDWORD(a2);
  v7 = a3;
  v8 = *(unsigned int *)(a1 + 44);
  v233 = a3;
  if ( (_DWORD)v8 != 2 )
  {
    v9 = *(_QWORD *)(a1 + 8);
LABEL_7:
    bzero(__dst, 0x400u);
    bzero(&__src[7], 0x3C8u);
    __src[0] = v4;
    __src[1] = v6;
    v11 = v5[6];
    v12 = v5[7];
    __src[2] = a3;
    __src[3] = v11;
    __src[4] = v5[4];
    __src[5] = v8;
    if ( (_DWORD)v12 )
    {
      v13 = 0;
      v14 = 0;
      do
      {
        if ( (v13 & 0x7F) == 0 )
        {
          __src[6] = ++v14;
          bzero(v239, 0x400u);
          bzero(v240, 0x400u);
          sub_10040F1F8(__dst, __src, v239);
          sub_10040F1F8(__dst, v239, v240);
        }
        *(_QWORD *)(v9 + 8 * v13) = v240[v13 & 0x7F];
        ++v13;
      }
      while ( v12 != v13 );
    }
    v234 = v9;
    v238 = 0;
    LODWORD(v10) = v12;
    v7 = v233;
    goto LABEL_13;
  }
  v9 = *(_QWORD *)(a1 + 8);
  if ( !(_DWORD)a2 && a3 < 2u )
    goto LABEL_7;
  v234 = *(_QWORD *)(a1 + 8);
  LODWORD(v10) = *(_DWORD *)(a1 + 28);
  v238 = 1;
LABEL_13:
  v237 = (v4 | v7) == 0;
  v15 = (unsigned int)(2 * v237);
  if ( (unsigned int)v15 < (unsigned int)v10 )
  {
    v16 = v5[8];
    v17 = v15 + v16 * v6 + v10 * a3;
    v18 = v17 % v16;
    v19 = v16 - 1;
    if ( v18 )
      v19 = -1;
    v20 = v19 + v17;
    v229 = a3;
    v235 = a3 + 1;
    v231 = v5;
    v232 = v4;
    v230 = v6;
    do
    {
      v21 = v5[8];
      if ( v17 % (unsigned int)v21 == 1 )
        v22 = v17 - 1;
      else
        v22 = v20;
      if ( (v238 & 1) != 0 )
        v23 = (__int64 *)(*(_QWORD *)(*(_QWORD *)v5 + 8LL) + (v22 << 10));
      else
        v23 = (__int64 *)(v234 + 8 * v15);
      v24 = *v23;
      v25 = HIDWORD(*v23) % v5[9];
      if ( v237 )
        v25 = v6;
      if ( v4 )
      {
        if ( v25 == v6 )
        {
          v26 = v15 + ~(_DWORD)v10;
        }
        else
        {
          if ( v15 )
            v30 = 0;
          else
            v30 = -1;
          v26 = v30 - v10;
        }
        v29 = v26 + v21;
        v28 = (unsigned int)(v10 * v235);
        if ( v7 == 3 )
          v28 = 0;
      }
      else if ( v7 )
      {
        v27 = v10 * v229;
        v28 = 0;
        if ( v25 == v6 )
          v29 = v15 + v27 - 1;
        else
          v29 = v27 - (v15 == 0);
      }
      else
      {
        v28 = 0;
        v29 = v15 - 1;
      }
      v31 = *(_QWORD *)(*(_QWORD *)v5 + 8LL);
      v32 = (const void *)(v31
                         + (((unsigned int)v25 * (unsigned __int64)(unsigned int)v21) << 10)
                         + (((v28
                            + v29
                            - 1
                            - (((((unsigned int)v24 * (unsigned __int64)(unsigned int)v24) >> 32) * v29) >> 32))
                           % v21) << 10));
      if ( v4 )
      {
        sub_10040F1F8(v31 + (v22 << 10), v32, v31 + ((unsigned __int64)v17 << 10));
      }
      else
      {
        v236 = v22;
        memcpy(__dst, v32, sizeof(__dst));
        for ( i = 0; i != 1024; i += 8 )
          *(_QWORD *)&__dst[i] ^= *(_QWORD *)(v31 + (v22 << 10) + i);
        memcpy(__src, __dst, sizeof(__src));
        for ( j = 0; j != 1024; j += 128 )
        {
          v35 = &__dst[j];
          v36 = *(_QWORD *)&__dst[j + 32];
          v37 = *(_QWORD *)&__dst[j + 40];
          v38 = v36 + *(_QWORD *)&__dst[j] + 2LL * (unsigned int)*(_QWORD *)&__dst[j] * (unsigned int)v36;
          v39 = v38 ^ *(_QWORD *)&__dst[j + 96];
          v40 = __ROR8__(v39, 32);
          v41 = v40 + *(_QWORD *)&__dst[j + 64] + (unsigned int)v40 * 2LL * (unsigned int)*(_QWORD *)&__dst[j + 64];
          v42 = v41 ^ v36;
          v43 = __ROR8__(v41 ^ v36, 24);
          v44 = (unsigned int)v43;
          v45 = 2LL * (unsigned int)v41;
          v46 = v37 + *(_QWORD *)&__dst[j + 8] + 2LL * (unsigned int)*(_QWORD *)&__dst[j + 8] * (unsigned int)v37;
          v47 = v43 + v38;
          v48 = v46 ^ *(_QWORD *)&__dst[j + 104];
          v49 = __ROR8__(v48, 32);
          v50 = v47 + v44 * 2LL * (unsigned int)v38;
          v51 = v49 + *(_QWORD *)&__dst[j + 72] + (unsigned int)v49 * 2LL * (unsigned int)*(_QWORD *)&__dst[j + 72];
          v52 = v51 ^ v37;
          v53 = __ROR8__(v51 ^ v37, 24);
          v54 = v50 ^ __ROR8__(v39, 32);
          v55 = v53 + v46 + (unsigned int)v53 * 2LL * (unsigned int)v46;
          v56 = __ROR8__(v54, 16);
          v57 = v55 ^ v49;
          v58 = *(_QWORD *)&__dst[j + 48];
          v59 = *(_QWORD *)&__dst[j + 56];
          v60 = __ROR8__(v55 ^ v49, 16);
          v61 = v58 + *(_QWORD *)&__dst[j + 16] + 2LL * (unsigned int)*(_QWORD *)&__dst[j + 16] * (unsigned int)v58;
          v62 = (unsigned int)v56;
          v63 = __ROR8__(v61 ^ *(_QWORD *)&__dst[j + 112], 32);
          v64 = v56 + v41;
          v65 = v63 + *(_QWORD *)&__dst[j + 80] + (unsigned int)v63 * 2LL * (unsigned int)*(_QWORD *)&__dst[j + 80];
          v66 = v65 ^ v58;
          v67 = __ROR8__(v65 ^ v58, 24);
          v68 = v67 + v61 + (unsigned int)v67 * 2LL * (unsigned int)v61;
          v69 = v68 ^ __ROR8__(v61 ^ *(_QWORD *)&__dst[j + 112], 32);
          v70 = v64 + v62 * v45;
          v71 = __ROR8__(v69, 16);
          v72 = v60 + v51 + (unsigned int)v60 * 2LL * (unsigned int)v51;
          v73 = v71 + v65 + (unsigned int)v71 * 2LL * (unsigned int)v65;
          v74 = v59 + *(_QWORD *)&__dst[j + 24] + 2LL * (unsigned int)*(_QWORD *)&__dst[j + 24] * (unsigned int)v59;
          v75 = v74 ^ *(_QWORD *)&__dst[j + 120];
          v76 = __ROR8__(v75, 32);
          v77 = v72 ^ __ROR8__(v52, 24);
          v78 = v76 + *(_QWORD *)&__dst[j + 88] + (unsigned int)v76 * 2LL * (unsigned int)*(_QWORD *)&__dst[j + 88];
          v79 = v78 ^ v59;
          v80 = __ROR8__(v79, 24);
          v81 = v80 + v74 + (unsigned int)v80 * 2LL * (unsigned int)v74;
          v82 = __ROR8__(v70 ^ __ROR8__(v42, 24), 63);
          v83 = __ROR8__(v81 ^ v76, 16);
          v84 = __ROR8__(v77, 63);
          v85 = v83 + v78 + (unsigned int)v83 * 2LL * (unsigned int)v78;
          v86 = __ROR8__(v73 ^ __ROR8__(v66, 24), 63);
          v87 = __ROR8__(v85 ^ __ROR8__(v79, 24), 63);
          v88 = v84 + v50 + (unsigned int)v84 * 2LL * (unsigned int)v50;
          v89 = v88 ^ __ROR8__(v81 ^ v76, 16);
          v90 = __ROR8__(v89, 32);
          v91 = v90 + v73 + (unsigned int)v90 * 2LL * (unsigned int)v73;
          v92 = v91 ^ __ROR8__(v77, 63);
          v93 = __ROR8__(v92, 24);
          v94 = (unsigned int)v93;
          v95 = v86 + v55 + (unsigned int)v86 * 2LL * (unsigned int)v55;
          v96 = v93 + v88;
          v97 = v95 ^ __ROR8__(v54, 16);
          v98 = __ROR8__(v97, 32);
          v99 = v96 + v94 * 2LL * (unsigned int)v88;
          v100 = v98 + v85 + (unsigned int)v98 * 2LL * (unsigned int)v85;
          v101 = v100 ^ v86;
          v102 = __ROR8__(v100 ^ v86, 24);
          v103 = __ROR8__(v89, 32);
          v104 = v102 + v95 + (unsigned int)v102 * 2LL * (unsigned int)v95;
          v105 = __ROR8__(v99 ^ v103, 16);
          *v35 = v99;
          v35[1] = v104;
          v106 = __ROR8__(v104 ^ __ROR8__(v97, 32), 16);
          v107 = 2LL * (unsigned int)v100;
          v108 = v87 + v68 + (unsigned int)v87 * 2LL * (unsigned int)v68;
          v109 = v108 ^ __ROR8__(v57, 16);
          v110 = __ROR8__(v109, 32);
          v111 = (unsigned int)v106;
          v112 = v110 + v70 + (unsigned int)v110 * 2LL * (unsigned int)v70;
          v113 = v112 ^ v87;
          v114 = __ROR8__(v112 ^ v87, 24);
          v115 = v106 + v100;
          v116 = v114 + v108 + (unsigned int)v114 * 2LL * (unsigned int)v108;
          v117 = v105 + v91 + (unsigned int)v105 * 2LL * (unsigned int)v91;
          v118 = __ROR8__(v116 ^ __ROR8__(v109, 32), 16);
          v35[12] = v106;
          v35[13] = v118;
          v119 = (unsigned int)v118;
          v120 = v115 + v111 * v107;
          v121 = v118 + v112;
          v122 = v81 + v82 + 2LL * (unsigned int)v81 * (unsigned int)v82;
          v123 = v122 ^ __ROR8__(v69, 16);
          v124 = __ROR8__(v123, 32);
          v35[10] = v117;
          v35[11] = v120;
          v125 = v121 + v119 * 2LL * (unsigned int)v112;
          v126 = v124 + v72 + (unsigned int)v124 * 2LL * (unsigned int)v72;
          v127 = v126 ^ v82;
          v128 = __ROR8__(v126 ^ v82, 24);
          v129 = v128 + v122 + (unsigned int)v128 * 2LL * (unsigned int)v122;
          v35[2] = v116;
          v35[3] = v129;
          v130 = __ROR8__(v129 ^ __ROR8__(v123, 32), 16);
          v35[14] = v130;
          v35[15] = v105;
          v131 = v130 + v126 + (unsigned int)v130 * 2LL * (unsigned int)v126;
          v35[8] = v125;
          v35[9] = v131;
          v35[6] = __ROR8__(v120 ^ __ROR8__(v101, 24), 63);
          v35[7] = __ROR8__(v125 ^ __ROR8__(v113, 24), 63);
          v35[4] = __ROR8__(v131 ^ __ROR8__(v127, 24), 63);
          v35[5] = __ROR8__(v117 ^ __ROR8__(v92, 24), 63);
        }
        for ( k = 0; k != 128; k += 16 )
        {
          v133 = (__int64 *)&__dst[k];
          v134 = *(_QWORD *)&__dst[k + 256];
          v135 = *(_QWORD *)&__dst[k + 264];
          v136 = v134 + *(_QWORD *)&__dst[k] + 2LL * (unsigned int)*(_QWORD *)&__dst[k] * (unsigned int)v134;
          v137 = v136 ^ *(_QWORD *)&__dst[k + 768];
          v138 = __ROR8__(v137, 32);
          v139 = v138 + *(_QWORD *)&__dst[k + 512] + (unsigned int)v138 * 2LL * (unsigned int)*(_QWORD *)&__dst[k + 512];
          v140 = v139 ^ v134;
          v141 = __ROR8__(v139 ^ v134, 24);
          v142 = 2LL
               * ((_DWORD)v134 + *(_DWORD *)&__dst[k] + 2 * (unsigned int)*(_QWORD *)&__dst[k] * (unsigned int)v134);
          v143 = 2LL * (unsigned int)v139;
          v144 = (unsigned int)v141;
          v145 = v135 + *(_QWORD *)&__dst[k + 8] + 2LL * (unsigned int)*(_QWORD *)&__dst[k + 8] * (unsigned int)v135;
          v146 = v145 ^ *(_QWORD *)&__dst[k + 776];
          v147 = v141 + v136;
          v148 = __ROR8__(v146, 32);
          v149 = v147 + v144 * v142;
          v150 = v148 + *(_QWORD *)&__dst[k + 520] + (unsigned int)v148 * 2LL * (unsigned int)*(_QWORD *)&__dst[k + 520];
          v151 = v150 ^ v135;
          v152 = __ROR8__(v150 ^ v135, 24);
          v153 = v149 ^ __ROR8__(v137, 32);
          v154 = v152 + v145 + (unsigned int)v152 * 2LL * (unsigned int)v145;
          v155 = __ROR8__(v153, 16);
          v156 = v154 ^ v148;
          v157 = 2LL
               * ((_DWORD)v148
                + *(_DWORD *)&__dst[k + 520]
                + (unsigned int)v148 * 2 * (unsigned int)*(_QWORD *)&__dst[k + 520]);
          v158 = *(_QWORD *)&__dst[k + 384];
          v159 = *(_QWORD *)&__dst[k + 392];
          v160 = __ROR8__(v154 ^ v148, 16);
          v161 = (unsigned int)v155;
          v162 = v158 + *(_QWORD *)&__dst[k + 128] + 2LL * (unsigned int)*(_QWORD *)&__dst[k + 128] * (unsigned int)v158;
          v163 = __ROR8__(v162 ^ *(_QWORD *)&__dst[k + 896], 32);
          v164 = v155 + v139;
          v165 = v163 + *(_QWORD *)&__dst[k + 640] + (unsigned int)v163 * 2LL * (unsigned int)*(_QWORD *)&__dst[k + 640];
          v166 = (unsigned int)v160;
          v167 = v165 ^ v158;
          v168 = __ROR8__(v167, 24);
          v169 = v160 + v150;
          v170 = v168 + v162 + (unsigned int)v168 * 2LL * (unsigned int)v162;
          v171 = v170 ^ __ROR8__(v162 ^ *(_QWORD *)&__dst[k + 896], 32);
          v172 = __ROR8__(v171, 16);
          v173 = v164 + v161 * v143;
          v174 = v169 + v166 * v157;
          v175 = v172 + v165 + (unsigned int)v172 * 2LL * (unsigned int)v165;
          v176 = v159 + *(_QWORD *)&__dst[k + 136] + 2LL * (unsigned int)*(_QWORD *)&__dst[k + 136] * (unsigned int)v159;
          v177 = v176 ^ *(_QWORD *)&__dst[k + 904];
          v178 = __ROR8__(v177, 32);
          v179 = v174 ^ __ROR8__(v151, 24);
          v180 = v178 + *(_QWORD *)&__dst[k + 648] + (unsigned int)v178 * 2LL * (unsigned int)*(_QWORD *)&__dst[k + 648];
          v181 = v180 ^ v159;
          v182 = __ROR8__(v181, 24);
          v183 = v175 ^ __ROR8__(v167, 24);
          v184 = v182 + v176 + (unsigned int)v182 * 2LL * (unsigned int)v176;
          v185 = __ROR8__(v173 ^ __ROR8__(v140, 24), 63);
          v186 = __ROR8__(v184 ^ v178, 16);
          v187 = __ROR8__(v179, 63);
          v188 = v186 + v180 + (unsigned int)v186 * 2LL * (unsigned int)v180;
          v189 = v188 ^ __ROR8__(v181, 24);
          v190 = __ROR8__(v183, 63);
          v191 = __ROR8__(v189, 63);
          v192 = v187 + v149 + (unsigned int)v187 * 2LL * (unsigned int)v149;
          v193 = v192 ^ __ROR8__(v184 ^ v178, 16);
          v194 = __ROR8__(v193, 32);
          v195 = v194 + v175 + (unsigned int)v194 * 2LL * (unsigned int)v175;
          v196 = v195 ^ __ROR8__(v179, 63);
          v197 = __ROR8__(v196, 24);
          v198 = v197 + v192 + (unsigned int)v197 * 2LL * (unsigned int)v192;
          v199 = v190 + v154 + (unsigned int)v190 * 2LL * (unsigned int)v154;
          v200 = v199 ^ __ROR8__(v153, 16);
          v201 = __ROR8__(v200, 32);
          v202 = __ROR8__(v198 ^ __ROR8__(v193, 32), 16);
          v203 = v201 + v188 + (unsigned int)v201 * 2LL * (unsigned int)v188;
          v204 = v203 ^ __ROR8__(v183, 63);
          v133[113] = v202;
          v205 = __ROR8__(v204, 24);
          v206 = v205 + v199 + (unsigned int)v205 * 2LL * (unsigned int)v199;
          *v133 = v198;
          v133[1] = v206;
          v207 = __ROR8__(v206 ^ __ROR8__(v200, 32), 16);
          v133[96] = v207;
          v208 = v191 + v170 + (unsigned int)v191 * 2LL * (unsigned int)v170;
          v209 = v208 ^ __ROR8__(v156, 16);
          v210 = __ROR8__(v209, 32);
          v211 = v210 + v173 + (unsigned int)v210 * 2LL * (unsigned int)v173;
          v212 = v202 + v195 + (unsigned int)v202 * 2LL * (unsigned int)v195;
          v213 = v211 ^ __ROR8__(v189, 63);
          v214 = __ROR8__(v213, 24);
          v133[80] = v212;
          v215 = v214 + v208 + (unsigned int)v214 * 2LL * (unsigned int)v208;
          v216 = __ROR8__(v215 ^ __ROR8__(v209, 32), 16);
          v217 = v207 + v203 + (unsigned int)v207 * 2LL * (unsigned int)v203;
          v133[97] = v216;
          v133[81] = v217;
          v218 = v216 + v211 + (unsigned int)v216 * 2LL * (unsigned int)v211;
          v219 = v184 + v185 + 2LL * (unsigned int)v184 * (unsigned int)v185;
          v220 = v217 ^ __ROR8__(v204, 24);
          v221 = __ROR8__(v219 ^ __ROR8__(v171, 16), 32);
          v133[64] = v218;
          v222 = v221 + v174 + (unsigned int)v221 * 2LL * (unsigned int)v174;
          v223 = v222 ^ v185;
          v224 = __ROR8__(v222 ^ v185, 24);
          v225 = v224 + v219 + (unsigned int)v224 * 2LL * (unsigned int)v219;
          v226 = __ROR8__(v225 ^ v221, 16);
          v133[16] = v215;
          v133[17] = v225;
          v133[112] = v226;
          v227 = v226 + v222 + (unsigned int)v226 * 2LL * (unsigned int)v222;
          v133[65] = v227;
          v133[48] = __ROR8__(v220, 63);
          v133[49] = __ROR8__(v218 ^ __ROR8__(v213, 24), 63);
          v133[32] = __ROR8__(v227 ^ __ROR8__(v223, 24), 63);
          v133[33] = __ROR8__(v212 ^ __ROR8__(v196, 24), 63);
        }
        memcpy((void *)(v31 + ((unsigned __int64)v17 << 10)), __src, 0x400u);
        v228 = 0;
        v4 = v232;
        v7 = v233;
        do
        {
          *(_QWORD *)(v31 + ((unsigned __int64)v17 << 10) + v228) ^= *(_QWORD *)&__dst[v228];
          v228 += 8;
        }
        while ( v228 != 1024 );
        v6 = v230;
        v5 = v231;
        LODWORD(v22) = v236;
      }
      ++v15;
      ++v17;
      v20 = v22 + 1;
      v10 = v5[7];
    }
    while ( v15 < v10 );
  }
}
