// _jq_yylex @ 0x1003cf1f0
__int64 __fastcall jq_yylex(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v4; // x8
  __int64 v5; // x9
  __int64 v6; // x10
  __int64 buffer; // x0
  _BYTE *v8; // x10
  unsigned __int64 *v9; // x24
  unsigned __int64 *v10; // x27
  _WORD *v11; // x12
  _BYTE *v12; // x13
  __int64 v13; // x0
  unsigned __int64 v14; // x21
  __int64 v15; // x8
  __int64 v16; // x9
  __int64 v17; // x10
  int v18; // w8
  __int64 v19; // x8
  __int64 v20; // x9
  __int64 v21; // x23
  int v22; // w10
  unsigned __int64 v23; // x11
  _BYTE *v24; // x8
  _BYTE *v25; // x9
  char *v26; // x9
  int v27; // w14
  int v28; // w10
  char v29; // t1
  size_t v30; // x20
  int v31; // w11
  int v32; // w27
  int v33; // w8
  int v34; // w9
  char *v35; // x24
  void *v36; // x20
  int v37; // w8
  char *v38; // x0
  int v39; // w8
  __int64 v40; // x23
  __int64 v41; // x24
  int v42; // w0
  int v44; // w27
  int v45; // w0
  int v46; // w0
  int v47; // w9
  unsigned __int64 *v48; // x24
  int v49; // w27
  int v50; // w20
  void *v51; // x0
  __int64 v52; // x8
  __int64 v53; // x9
  __int64 v54; // x9
  __int64 v55; // x8
  __int64 v56; // x8
  __int64 v57; // x10
  unsigned __int64 *v58; // x8
  _WORD *v59; // x21
  __int64 v60; // x8
  __int64 v61; // x8
  __int64 v62; // x9
  int v63; // w10
  int v64; // w8
  __int64 v65; // x9
  _DWORD *v66; // x9
  int v67; // w10
  _DWORD *v68; // x9
  int v69; // w10
  _WORD *v70; // x21
  _DWORD *v71; // x9
  int v72; // w10
  _WORD *v73; // x21
  __int64 v74; // x20
  _DWORD *v75; // x9
  int v76; // w10
  _DWORD *v77; // x9
  int v78; // w10
  int v79; // w9
  _DWORD *v80; // x10
  __int64 *v81; // x20
  __int64 v82; // x1
  _DWORD *v83; // x9
  int v84; // w10
  _DWORD *v85; // x9
  int v86; // w10
  int v87; // w1
  int v88; // w9
  _DWORD *v89; // x10
  __int64 *v90; // x20
  __int64 v91; // x1
  _DWORD *v92; // x9
  int v93; // w10
  int v94; // w11
  __int64 v95; // x20
  __int64 v96; // x1
  _DWORD *v97; // x21
  __int64 *v98; // x22
  unsigned __int8 *v99; // x19
  unsigned __int8 v100; // w0
  __int64 v101; // x1
  int v102; // w0
  __int64 v103; // x1
  _DWORD *v104; // x9
  int v105; // w10
  _DWORD *v106; // x9
  int v107; // w10
  _DWORD *v108; // x9
  int v109; // w10
  _DWORD *v110; // x9
  int v111; // w10
  _DWORD *v112; // x9
  int v113; // w10
  __int64 v114; // x1
  int v115; // w9
  _DWORD *v116; // x10
  __int64 *v117; // x20
  __int64 v118; // x1
  _DWORD *v119; // x9
  int v120; // w10
  int v121; // w9
  _DWORD *v122; // x10
  __int64 *v123; // x20
  __int64 v124; // x1
  _DWORD *v125; // x9
  int v126; // w10
  _DWORD *v127; // x9
  int v128; // w10
  _DWORD *v129; // x9
  int v130; // w10
  _DWORD *v131; // x9
  int v132; // w10
  _DWORD *v133; // x9
  int v134; // w10
  int v135; // w9
  int v136; // w10
  _DWORD *v137; // x11
  __int64 *v138; // x20
  __int64 v139; // x1
  _DWORD *v140; // x9
  int v141; // w10
  _DWORD *v142; // x9
  int v143; // w10
  _DWORD *v144; // x9
  int v145; // w10
  _DWORD *v146; // x9
  int v147; // w10
  _DWORD *v148; // x9
  int v149; // w10
  _DWORD *v150; // x9
  int v151; // w10
  _DWORD *v152; // x9
  int v153; // w10
  _DWORD *v154; // x9
  int v155; // w10
  _DWORD *v156; // x9
  int v157; // w10
  _DWORD *v158; // x9
  int v159; // w10
  _DWORD *v160; // x9
  int v161; // w10
  _DWORD *v162; // x9
  int v163; // w10
  _DWORD *v164; // x9
  int v165; // w10
  _DWORD *v166; // x9
  int v167; // w10
  _DWORD *v168; // x9
  int v169; // w10
  _DWORD *v170; // x9
  int v171; // w10
  _DWORD *v172; // x9
  int v173; // w10
  _DWORD *v174; // x9
  int v175; // w10
  _DWORD *v176; // x9
  int v177; // w10
  _DWORD *v178; // x9
  int v179; // w10
  _DWORD *v180; // x9
  int v181; // w10
  _DWORD *v182; // x9
  int v183; // w10
  _DWORD *v184; // x9
  int v185; // w10
  _DWORD *v187; // x9
  int v188; // w10
  int v189; // w9
  _DWORD *v190; // x10
  __int64 *v191; // x20
  __int64 v192; // x1
  _DWORD *v193; // x9
  int v194; // w10
  _DWORD *v195; // x9
  int v196; // w10
  __int64 v197; // [xsp+10h] [xbp-80h]
  unsigned __int64 *v198; // [xsp+18h] [xbp-78h]
  __int64 v199; // [xsp+20h] [xbp-70h]
  unsigned __int64 *v200; // [xsp+28h] [xbp-68h]
  int v201; // [xsp+30h] [xbp-60h]
  _BYTE *v202; // [xsp+38h] [xbp-58h]

  *(_QWORD *)(a3 + 144) = a1;
  *(_QWORD *)(a3 + 152) = a2;
  if ( !*(_DWORD *)(a3 + 72) )
  {
    *(_DWORD *)(a3 + 72) = 1;
    if ( !*(_DWORD *)(a3 + 76) )
      *(_DWORD *)(a3 + 76) = 1;
    if ( !*(_QWORD *)(a3 + 8) )
      *(_QWORD *)(a3 + 8) = __stdinp;
    if ( !*(_QWORD *)(a3 + 16) )
      *(_QWORD *)(a3 + 16) = __stdoutp;
    v4 = *(_QWORD *)(a3 + 40);
    if ( !v4 || (v5 = *(_QWORD *)(a3 + 24), (v6 = *(_QWORD *)(v4 + 8 * v5)) == 0) )
    {
      sub_1003D0198(a3);
      buffer = jq_yy_create_buffer(*(_QWORD *)(a3 + 8), 0x4000, a3);
      v5 = *(_QWORD *)(a3 + 24);
      *(_QWORD *)(*(_QWORD *)(a3 + 40) + 8 * v5) = buffer;
      v4 = *(_QWORD *)(a3 + 40);
      v6 = *(_QWORD *)(v4 + 8 * v5);
    }
    *(_DWORD *)(a3 + 52) = *(_DWORD *)(v6 + 28);
    v8 = *(_BYTE **)(v6 + 16);
    *(_QWORD *)(a3 + 64) = v8;
    *(_QWORD *)(a3 + 128) = v8;
    *(_QWORD *)(a3 + 8) = **(_QWORD **)(v4 + 8 * v5);
    *(_BYTE *)(a3 + 48) = *v8;
  }
  v9 = (unsigned __int64 *)(a3 + 64);
  v10 = (unsigned __int64 *)(a3 + 112);
  v11 = &unk_10060F840;
LABEL_13:
  v12 = *(_BYTE **)(a3 + 64);
  *v12 = *(_BYTE *)(a3 + 48);
  LODWORD(v13) = *(_DWORD *)(a3 + 76);
  v14 = (unsigned __int64)v12;
  while ( 1 )
  {
    do
    {
LABEL_14:
      v15 = byte_10060F740[*(unsigned __int8 *)v14];
      if ( v11[(int)v13] )
      {
        *(_DWORD *)(a3 + 104) = v13;
        *(_QWORD *)(a3 + 112) = v14;
      }
      v16 = (int)v13;
      v17 = word_10060FCAC[(int)v13] + v15;
      if ( (_DWORD)v13 != (__int16)word_10060F996[v17] )
      {
        do
        {
          v16 = (__int16)word_10060FE20[v16];
          if ( v16 >= 171 )
            v15 = byte_10060FF94[v15];
          v17 = word_10060FCAC[v16] + v15;
        }
        while ( word_10060F996[v17] != (unsigned __int16)v16 );
      }
      v13 = (__int16)word_10060FFCA[v17];
      ++v14;
    }
    while ( word_10060FCAC[v13] != 341 );
    while ( 2 )
    {
      LOWORD(v18) = v11[(int)v13];
      if ( !(_WORD)v18 )
      {
        v14 = *(_QWORD *)(a3 + 112);
        LOWORD(v18) = v11[*(int *)(a3 + 104)];
      }
      v18 = (__int16)v18;
      *(_QWORD *)(a3 + 128) = v12;
      v202 = v12;
      *(_DWORD *)(a3 + 56) = v14 - (_DWORD)v12;
      *(_BYTE *)(a3 + 48) = *(_BYTE *)v14;
      *(_BYTE *)v14 = 0;
      *(_QWORD *)(a3 + 64) = v14;
LABEL_24:
      switch ( v18 )
      {
        case 0:
          *(_BYTE *)v14 = *(_BYTE *)(a3 + 48);
          LODWORD(v13) = *(_DWORD *)(a3 + 104);
          v58 = v10;
          v12 = v202;
          goto LABEL_94;
        case 1:
          v68 = *(_DWORD **)(a3 + 152);
          v69 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v68 = *(_DWORD *)a3;
          v68[1] = v69;
          *(_DWORD *)a3 = v69;
          v70 = v11;
          sub_1003D02A4(6, a3);
          v11 = v70;
          goto LABEL_13;
        case 2:
        case 51:
          v66 = *(_DWORD **)(a3 + 152);
          v67 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v66 = *(_DWORD *)a3;
          v66[1] = v67;
          *(_DWORD *)a3 = v67;
          goto LABEL_13;
        case 3:
          v71 = *(_DWORD **)(a3 + 152);
          v72 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v71 = *(_DWORD *)a3;
          v71[1] = v72;
          *(_DWORD *)a3 = v72;
          goto LABEL_100;
        case 4:
          v150 = *(_DWORD **)(a3 + 152);
          v151 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v150 = *(_DWORD *)a3;
          v150[1] = v151;
          *(_DWORD *)a3 = v151;
          return 267;
        case 5:
          v162 = *(_DWORD **)(a3 + 152);
          v163 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v162 = *(_DWORD *)a3;
          v162[1] = v163;
          *(_DWORD *)a3 = v163;
          return 266;
        case 6:
          v168 = *(_DWORD **)(a3 + 152);
          v169 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v168 = *(_DWORD *)a3;
          v168[1] = v169;
          *(_DWORD *)a3 = v169;
          return 269;
        case 7:
          v148 = *(_DWORD **)(a3 + 152);
          v149 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v148 = *(_DWORD *)a3;
          v148[1] = v149;
          *(_DWORD *)a3 = v149;
          return 272;
        case 8:
          v152 = *(_DWORD **)(a3 + 152);
          v153 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v152 = *(_DWORD *)a3;
          v152[1] = v153;
          *(_DWORD *)a3 = v153;
          return 273;
        case 9:
          v166 = *(_DWORD **)(a3 + 152);
          v167 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v166 = *(_DWORD *)a3;
          v166[1] = v167;
          *(_DWORD *)a3 = v167;
          return 271;
        case 10:
          v178 = *(_DWORD **)(a3 + 152);
          v179 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v178 = *(_DWORD *)a3;
          v178[1] = v179;
          *(_DWORD *)a3 = v179;
          return 270;
        case 11:
          v170 = *(_DWORD **)(a3 + 152);
          v171 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v170 = *(_DWORD *)a3;
          v170[1] = v171;
          *(_DWORD *)a3 = v171;
          return 274;
        case 12:
          v146 = *(_DWORD **)(a3 + 152);
          v147 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v146 = *(_DWORD *)a3;
          v146[1] = v147;
          *(_DWORD *)a3 = v147;
          return 275;
        case 13:
          v180 = *(_DWORD **)(a3 + 152);
          v181 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v180 = *(_DWORD *)a3;
          v180[1] = v181;
          *(_DWORD *)a3 = v181;
          return 276;
        case 14:
          v164 = *(_DWORD **)(a3 + 152);
          v165 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v164 = *(_DWORD *)a3;
          v164[1] = v165;
          *(_DWORD *)a3 = v165;
          return 277;
        case 15:
          v182 = *(_DWORD **)(a3 + 152);
          v183 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v182 = *(_DWORD *)a3;
          v182[1] = v183;
          *(_DWORD *)a3 = v183;
          return 281;
        case 16:
          v154 = *(_DWORD **)(a3 + 152);
          v155 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v154 = *(_DWORD *)a3;
          v154[1] = v155;
          *(_DWORD *)a3 = v155;
          return 282;
        case 17:
          v156 = *(_DWORD **)(a3 + 152);
          v157 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v156 = *(_DWORD *)a3;
          v156[1] = v157;
          *(_DWORD *)a3 = v157;
          return 280;
        case 18:
          v174 = *(_DWORD **)(a3 + 152);
          v175 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v174 = *(_DWORD *)a3;
          v174[1] = v175;
          *(_DWORD *)a3 = v175;
          return 278;
        case 19:
          v144 = *(_DWORD **)(a3 + 152);
          v145 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v144 = *(_DWORD *)a3;
          v144[1] = v145;
          *(_DWORD *)a3 = v145;
          return 279;
        case 20:
          v133 = *(_DWORD **)(a3 + 152);
          v134 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v133 = *(_DWORD *)a3;
          v133[1] = v134;
          *(_DWORD *)a3 = v134;
          return 268;
        case 21:
          v160 = *(_DWORD **)(a3 + 152);
          v161 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v160 = *(_DWORD *)a3;
          v160[1] = v161;
          *(_DWORD *)a3 = v161;
          return 283;
        case 22:
          v176 = *(_DWORD **)(a3 + 152);
          v177 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v176 = *(_DWORD *)a3;
          v176[1] = v177;
          *(_DWORD *)a3 = v177;
          return 284;
        case 23:
          v127 = *(_DWORD **)(a3 + 152);
          v128 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v127 = *(_DWORD *)a3;
          v127[1] = v128;
          *(_DWORD *)a3 = v128;
          return 285;
        case 24:
          v158 = *(_DWORD **)(a3 + 152);
          v159 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v158 = *(_DWORD *)a3;
          v158[1] = v159;
          *(_DWORD *)a3 = v159;
          return 286;
        case 25:
          v140 = *(_DWORD **)(a3 + 152);
          v141 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v140 = *(_DWORD *)a3;
          v140[1] = v141;
          *(_DWORD *)a3 = v141;
          return 287;
        case 26:
          v85 = *(_DWORD **)(a3 + 152);
          v86 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v85 = *(_DWORD *)a3;
          v85[1] = v86;
          *(_DWORD *)a3 = v86;
          return 288;
        case 27:
          v142 = *(_DWORD **)(a3 + 152);
          v143 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v142 = *(_DWORD *)a3;
          v142[1] = v143;
          *(_DWORD *)a3 = v143;
          return 289;
        case 28:
          v110 = *(_DWORD **)(a3 + 152);
          v111 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v110 = *(_DWORD *)a3;
          v110[1] = v111;
          *(_DWORD *)a3 = v111;
          return 290;
        case 29:
          v131 = *(_DWORD **)(a3 + 152);
          v132 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v131 = *(_DWORD *)a3;
          v131[1] = v132;
          *(_DWORD *)a3 = v132;
          return 291;
        case 30:
          v172 = *(_DWORD **)(a3 + 152);
          v173 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v172 = *(_DWORD *)a3;
          v172[1] = v173;
          *(_DWORD *)a3 = v173;
          return 292;
        case 31:
          v112 = *(_DWORD **)(a3 + 152);
          v113 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v112 = *(_DWORD *)a3;
          v112[1] = v113;
          *(_DWORD *)a3 = v113;
          return 265;
        case 32:
          v119 = *(_DWORD **)(a3 + 152);
          v120 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v119 = *(_DWORD *)a3;
          v119[1] = v120;
          *(_DWORD *)a3 = v120;
          return 293;
        case 33:
          v187 = *(_DWORD **)(a3 + 152);
          v188 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v187 = *(_DWORD *)a3;
          v187[1] = v188;
          *(_DWORD *)a3 = v188;
          return 294;
        case 34:
          v83 = *(_DWORD **)(a3 + 152);
          v84 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v83 = *(_DWORD *)a3;
          v83[1] = v84;
          *(_DWORD *)a3 = v84;
          return 295;
        case 35:
          v125 = *(_DWORD **)(a3 + 152);
          v126 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v125 = *(_DWORD *)a3;
          v125[1] = v126;
          *(_DWORD *)a3 = v126;
          return 264;
        case 36:
          v106 = *(_DWORD **)(a3 + 152);
          v107 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v106 = *(_DWORD *)a3;
          v106[1] = v107;
          *(_DWORD *)a3 = v107;
          return 296;
        case 37:
          v108 = *(_DWORD **)(a3 + 152);
          v109 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v108 = *(_DWORD *)a3;
          v108[1] = v109;
          *(_DWORD *)a3 = v109;
          return (unsigned int)**(char **)(a3 + 128);
        case 38:
          v104 = *(_DWORD **)(a3 + 152);
          v105 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v104 = *(_DWORD *)a3;
          v104[1] = v105;
          *(_DWORD *)a3 = v105;
          v74 = (unsigned int)**(char **)(a3 + 128);
          sub_1003D037C(v74, a3);
          return v74;
        case 39:
          v184 = *(_DWORD **)(a3 + 152);
          v185 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v184 = *(_DWORD *)a3;
          v184[1] = v185;
          *(_DWORD *)a3 = v185;
          return sub_1003D03E8((unsigned int)**(char **)(a3 + 128), (unsigned int)((*(_DWORD *)(a3 + 76) - 1) / 2), a3);
        case 40:
          v135 = *(_DWORD *)(a3 + 56);
          v136 = v135 + *(_DWORD *)a3;
          v138 = *(__int64 **)(a3 + 144);
          v137 = *(_DWORD **)(a3 + 152);
          *v137 = *(_DWORD *)a3;
          v137[1] = v136;
          *(_DWORD *)a3 = v136;
          *v138 = jv_string_sized((char *)(*(_QWORD *)(a3 + 128) + 1LL), (unsigned int)(v135 - 1));
          v138[1] = v139;
          return 263;
        case 41:
          v87 = *(_DWORD *)(a3 + 56);
          v88 = v87 + *(_DWORD *)a3;
          v90 = *(__int64 **)(a3 + 144);
          v89 = *(_DWORD **)(a3 + 152);
          *v89 = *(_DWORD *)a3;
          v89[1] = v88;
          *(_DWORD *)a3 = v88;
          *v90 = jv_parse_sized(*(unsigned __int8 **)(a3 + 128), v87);
          v90[1] = v91;
          return 262;
        case 42:
          v193 = *(_DWORD **)(a3 + 152);
          v194 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v193 = *(_DWORD *)a3;
          v193[1] = v194;
          *(_DWORD *)a3 = v194;
          sub_1003D02A4(5, a3);
          return 297;
        case 43:
          v77 = *(_DWORD **)(a3 + 152);
          v78 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v77 = *(_DWORD *)a3;
          v77[1] = v78;
          *(_DWORD *)a3 = v78;
          sub_1003D02A4(4, a3);
          return 299;
        case 44:
          v129 = *(_DWORD **)(a3 + 152);
          v130 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v129 = *(_DWORD *)a3;
          v129[1] = v130;
          *(_DWORD *)a3 = v130;
          sub_1003D033C(a3);
          return 301;
        case 45:
          v92 = *(_DWORD **)(a3 + 152);
          v93 = *(_DWORD *)(a3 + 56);
          v94 = v93 + *(_DWORD *)a3;
          *v92 = *(_DWORD *)a3;
          v92[1] = v94;
          *(_DWORD *)a3 = v94;
          v95 = jv_string_fmt("\"%.*s\"", v93, *(const char **)(a3 + 128));
          v97 = (_DWORD *)v96;
          v98 = *(__int64 **)(a3 + 144);
          v99 = (unsigned __int8 *)jv_string_value(v95, v96);
          v100 = jv_copy(v95, v97);
          v102 = jv_string_length_bytes(v100, v101);
          *v98 = jv_parse_sized(v99, v102);
          v98[1] = v103;
          jv_free(v95, v97);
          return 298;
        case 46:
          v114 = *(unsigned int *)(a3 + 56);
          v115 = v114 + *(_DWORD *)a3;
          v117 = *(__int64 **)(a3 + 144);
          v116 = *(_DWORD **)(a3 + 152);
          *v116 = *(_DWORD *)a3;
          v116[1] = v115;
          *(_DWORD *)a3 = v115;
          *v117 = jv_string_sized(*(char **)(a3 + 128), v114);
          v117[1] = v118;
          return 298;
        case 47:
        case 52:
          v75 = *(_DWORD **)(a3 + 152);
          v76 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v75 = *(_DWORD *)a3;
          v75[1] = v76;
          *(_DWORD *)a3 = v76;
          return 258;
        case 48:
          v121 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          v123 = *(__int64 **)(a3 + 144);
          v122 = *(_DWORD **)(a3 + 152);
          *v122 = *(_DWORD *)a3;
          v122[1] = v121;
          *(_DWORD *)a3 = v121;
          *v123 = jv_string(*(const char **)(a3 + 128));
          v123[1] = v124;
          return 259;
        case 49:
          v189 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          v191 = *(__int64 **)(a3 + 144);
          v190 = *(_DWORD **)(a3 + 152);
          *v190 = *(_DWORD *)a3;
          v190[1] = v189;
          *(_DWORD *)a3 = v189;
          *v191 = jv_string((const char *)(*(_QWORD *)(a3 + 128) + 1LL));
          v191[1] = v192;
          return 260;
        case 50:
          v79 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          v81 = *(__int64 **)(a3 + 144);
          v80 = *(_DWORD **)(a3 + 152);
          *v80 = *(_DWORD *)a3;
          v80[1] = v79;
          *(_DWORD *)a3 = v79;
          *v81 = jv_string((const char *)(*(_QWORD *)(a3 + 128) + 1LL));
          v81[1] = v82;
          return 261;
        case 53:
          v195 = *(_DWORD **)(a3 + 152);
          v196 = *(_DWORD *)(a3 + 56) + *(_DWORD *)a3;
          *v195 = *(_DWORD *)a3;
          v195[1] = v196;
          *(_DWORD *)a3 = v196;
          sub_1003D0440("flex scanner jammed");
        case 54:
          v199 = *(_QWORD *)(a3 + 128);
          *(_BYTE *)v14 = *(_BYTE *)(a3 + 48);
          v19 = *(_QWORD *)(a3 + 40);
          v20 = *(_QWORD *)(a3 + 24);
          v21 = *(_QWORD *)(v19 + 8 * v20);
          if ( *(_DWORD *)(v21 + 56) )
          {
            v22 = *(_DWORD *)(a3 + 52);
          }
          else
          {
            v22 = *(_DWORD *)(v21 + 28);
            *(_DWORD *)(a3 + 52) = v22;
            *(_QWORD *)v21 = *(_QWORD *)(a3 + 8);
            v21 = *(_QWORD *)(v19 + 8 * v20);
            *(_DWORD *)(v21 + 56) = 1;
          }
          v23 = *v9;
          v24 = *(_BYTE **)(v21 + 8);
          v25 = &v24[v22];
          if ( *v9 > (unsigned __int64)v25 )
          {
            if ( v23 > (unsigned __int64)(v25 + 1) )
              sub_1003D0440("fatal flex scanner internal error--end of buffer missed");
            v26 = *(char **)(a3 + 128);
            if ( !*(_DWORD *)(v21 + 52) )
            {
              v11 = &unk_10060F840;
              if ( v23 - (_QWORD)v26 == 1 )
                goto LABEL_81;
              v65 = v22;
LABEL_93:
              *(_QWORD *)(a3 + 64) = &v24[v65];
              LODWORD(v13) = sub_1003D0474(a3);
              v12 = *(_BYTE **)(a3 + 128);
              v58 = v9;
              v11 = &unk_10060F840;
LABEL_94:
              v14 = *v58;
              continue;
            }
            v27 = ~(_DWORD)v26 + v23;
            if ( v27 >= 1 )
            {
              v28 = ~(_DWORD)v26 + v23;
              do
              {
                v29 = *v26++;
                *v24++ = v29;
                --v28;
              }
              while ( v28 );
              v21 = *(_QWORD *)(*(_QWORD *)(a3 + 40) + 8LL * *(_QWORD *)(a3 + 24));
            }
            v200 = v9;
            v201 = v27;
            if ( *(_DWORD *)(v21 + 56) == 2 )
            {
              *(_DWORD *)(a3 + 52) = 0;
              goto LABEL_37;
            }
            v198 = v10;
            v32 = ~v27;
            v33 = *(_DWORD *)(v21 + 24);
            v34 = v33 + ~v27;
            if ( v34 <= 0 )
            {
              v35 = (char *)*v9;
              do
              {
                if ( !*(_DWORD *)(v21 + 32) )
                {
                  *(_QWORD *)(v21 + 8) = 0;
LABEL_152:
                  sub_1003D0440("fatal error - scanner input buffer overflow");
                }
                v36 = *(void **)(v21 + 8);
                if ( v33 >= 1 )
                  v37 = 2 * v33;
                else
                  v37 = v33 - ((unsigned int)-v33 >> 3);
                *(_DWORD *)(v21 + 24) = v37;
                v38 = (char *)jv_mem_realloc(v36, v37 + 2);
                *(_QWORD *)(v21 + 8) = v38;
                if ( !v38 )
                  goto LABEL_152;
                v35 = &v38[(int)v35 - (int)v36];
                *(_QWORD *)(a3 + 64) = v35;
                v21 = *(_QWORD *)(*(_QWORD *)(a3 + 40) + 8LL * *(_QWORD *)(a3 + 24));
                v33 = *(_DWORD *)(v21 + 24);
                v34 = v33 + v32;
              }
              while ( v33 + v32 < 1 );
              v9 = v200;
              v27 = v201;
            }
            if ( (unsigned int)v34 >= 0x2000 )
              v30 = 0x2000;
            else
              v30 = (unsigned int)v34;
            v39 = *(_DWORD *)(v21 + 36);
            v40 = v27;
            if ( v39 )
            {
              v41 = 0;
              v197 = v27;
              while ( 1 )
              {
                v42 = getc(*(FILE **)(a3 + 8));
                if ( v42 == -1 || v42 == 10 )
                  break;
                *(_BYTE *)(*(_QWORD *)(*(_QWORD *)(*(_QWORD *)(a3 + 40) + 8LL * *(_QWORD *)(a3 + 24)) + 8LL) + v40) = v42;
                --v41;
                ++v40;
                if ( -(__int64)(unsigned int)v30 == v41 )
                  goto LABEL_62;
              }
              LODWORD(v30) = -(int)v41;
LABEL_62:
              v9 = v200;
              v10 = v198;
              v11 = &unk_10060F840;
              if ( v42 == -1 )
              {
                v46 = ferror(*(FILE **)(a3 + 8));
                v11 = &unk_10060F840;
                if ( v46 )
LABEL_155:
                  sub_1003D0440("input in flex scanner failed");
              }
              else if ( v42 == 10 )
              {
                v31 = 0;
                *(_BYTE *)(*(_QWORD *)(*(_QWORD *)(*(_QWORD *)(a3 + 40) + 8LL * *(_QWORD *)(a3 + 24)) + 8LL)
                         + v197
                         + (unsigned int)v30) = 10;
                *(_DWORD *)(a3 + 52) = v30 + 1;
                v21 = *(_QWORD *)(*(_QWORD *)(a3 + 40) + 8LL * *(_QWORD *)(a3 + 24));
                *(_DWORD *)(v21 + 28) = v30 + 1;
                LODWORD(v30) = v30 + 1;
                goto LABEL_73;
              }
              *(_DWORD *)(a3 + 52) = v30;
              v21 = *(_QWORD *)(*(_QWORD *)(a3 + 40) + 8LL * *(_QWORD *)(a3 + 24));
              *(_DWORD *)(v21 + 28) = v30;
              if ( (_DWORD)v30 )
              {
                v31 = 0;
LABEL_73:
                v27 = v201;
LABEL_76:
                v47 = v30 + v27;
                if ( (int)v30 + v27 <= *(_DWORD *)(v21 + 24) )
                {
                  v55 = *(_QWORD *)(v21 + 8);
                }
                else
                {
                  v48 = v10;
                  v49 = v31;
                  v50 = v47 + ((int)v30 >> 1);
                  v51 = jv_mem_realloc(*(void **)(v21 + 8), v50);
                  v52 = *(_QWORD *)(a3 + 40);
                  v53 = *(_QWORD *)(a3 + 24);
                  *(_QWORD *)(*(_QWORD *)(v52 + 8 * v53) + 8LL) = v51;
                  v54 = *(_QWORD *)(v52 + 8 * v53);
                  v55 = *(_QWORD *)(v54 + 8);
                  if ( !v55 )
                    sub_1003D0440("out of dynamic memory in yy_get_next_buffer()");
                  *(_DWORD *)(v54 + 24) = v50 - 2;
                  v47 = *(_DWORD *)(a3 + 52) + v201;
                  v11 = &unk_10060F840;
                  v31 = v49;
                  v10 = v48;
                  v9 = v200;
                }
                *(_DWORD *)(a3 + 52) = v47;
                *(_BYTE *)(v55 + v47) = 0;
                *(_BYTE *)(*(_QWORD *)(*(_QWORD *)(*(_QWORD *)(a3 + 40) + 8LL * *(_QWORD *)(a3 + 24)) + 8LL)
                         + *(int *)(a3 + 52)
                         + 1LL) = 0;
                v56 = *(_QWORD *)(a3 + 40);
                v57 = *(_QWORD *)(a3 + 24);
                v26 = *(char **)(*(_QWORD *)(v56 + 8 * v57) + 8LL);
                *(_QWORD *)(a3 + 128) = v26;
                if ( v31 == 1 )
                {
LABEL_81:
                  *(_DWORD *)(a3 + 80) = 0;
                  *(_QWORD *)(a3 + 64) = v26;
                  v18 = (*(_DWORD *)(a3 + 76) - 1) / 2 + 55;
                  goto LABEL_24;
                }
                if ( v31 )
                {
                  v24 = *(_BYTE **)(*(_QWORD *)(v56 + 8 * v57) + 8LL);
                  v65 = *(int *)(a3 + 52);
                  goto LABEL_93;
                }
                *(_QWORD *)(a3 + 64) = &v26[~(_DWORD)v199 + (int)v14];
                LODWORD(v13) = sub_1003D0474(a3);
                v11 = &unk_10060F840;
                v14 = *(_QWORD *)(a3 + 64);
                v12 = *(_BYTE **)(a3 + 128);
                goto LABEL_14;
              }
              v27 = v201;
              if ( !v201 )
              {
LABEL_75:
                jq_yyrestart(*(_QWORD *)(a3 + 8), a3);
                v27 = v201;
                v11 = &unk_10060F840;
                LODWORD(v30) = *(_DWORD *)(a3 + 52);
                v21 = *(_QWORD *)(*(_QWORD *)(a3 + 40) + 8LL * *(_QWORD *)(a3 + 24));
                v31 = 1;
                goto LABEL_76;
              }
            }
            else
            {
              v44 = v27;
              *__error() = 0;
              v45 = fread(
                      (void *)(*(_QWORD *)(*(_QWORD *)(*(_QWORD *)(a3 + 40) + 8LL * *(_QWORD *)(a3 + 24)) + 8LL) + v44),
                      1u,
                      v30,
                      *(FILE **)(a3 + 8));
              *(_DWORD *)(a3 + 52) = v45;
              v10 = v198;
              if ( v45 )
              {
LABEL_69:
                v31 = 0;
                v21 = *(_QWORD *)(*(_QWORD *)(a3 + 40) + 8LL * *(_QWORD *)(a3 + 24));
                *(_DWORD *)(v21 + 28) = v45;
                LODWORD(v30) = v45;
                v11 = &unk_10060F840;
                goto LABEL_73;
              }
              while ( ferror(*(FILE **)(a3 + 8)) )
              {
                if ( *__error() != 4 )
                  goto LABEL_155;
                *__error() = 0;
                clearerr(*(FILE **)(a3 + 8));
                v45 = fread(
                        (void *)(*(_QWORD *)(*(_QWORD *)(*(_QWORD *)(a3 + 40) + 8LL * *(_QWORD *)(a3 + 24)) + 8LL) + v40),
                        1u,
                        v30,
                        *(FILE **)(a3 + 8));
                *(_DWORD *)(a3 + 52) = v45;
                if ( v45 )
                  goto LABEL_69;
              }
              v21 = *(_QWORD *)(*(_QWORD *)(a3 + 40) + 8LL * *(_QWORD *)(a3 + 24));
              v27 = v201;
LABEL_37:
              *(_DWORD *)(v21 + 28) = 0;
              v11 = &unk_10060F840;
              if ( !v27 )
                goto LABEL_75;
            }
            LODWORD(v30) = 0;
            v31 = 2;
            *(_DWORD *)(v21 + 56) = 2;
            goto LABEL_76;
          }
          *(_QWORD *)(a3 + 64) = *(_QWORD *)(a3 + 128) + ~(_DWORD)v199 + (int)v14;
          v59 = v11;
          LODWORD(v13) = sub_1003D0474(a3);
          v11 = v59;
          if ( v59[(int)v13] )
          {
            v60 = *(_QWORD *)(a3 + 64);
            *(_DWORD *)(a3 + 104) = v13;
            *(_QWORD *)(a3 + 112) = v60;
          }
          v61 = (int)v13;
          v62 = word_10060FCAC[(int)v13] + 1LL;
          if ( (_DWORD)v13 != (__int16)word_10060F996[v62] )
          {
            do
            {
              v63 = word_10060FE20[v61];
              v61 = (__int16)v63;
              v62 = word_10060FCAC[(__int16)v63] + 1LL;
            }
            while ( v63 != word_10060F996[v62] );
          }
          v12 = *(_BYTE **)(a3 + 128);
          if ( !v62 || (v64 = word_10060FFCA[v62], v64 == 170) )
          {
            v58 = v9;
            goto LABEL_94;
          }
          LODWORD(v13) = (__int16)v64;
          v14 = *v9 + 1;
          *v9 = v14;
          break;
        case 55:
        case 56:
        case 57:
        case 58:
        case 59:
        case 60:
          return 0;
        case 61:
LABEL_100:
          v73 = v11;
          sub_1003D033C(a3);
          v11 = v73;
          goto LABEL_13;
        default:
          sub_1003D0440("fatal flex scanner internal error--no action found");
      }
      break;
    }
  }
}
