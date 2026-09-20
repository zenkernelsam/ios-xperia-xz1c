// _blake3_hasher_update @ 0x1002475ac
double __fastcall blake3_hasher_update(
        __int128 *a1,
        char *a2,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        int8x8_t a35,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12,
        __int64 a13,
        __int64 a14,
        __int64 a15,
        __int64 a16,
        __int64 a17,
        char *a18,
        __int64 a19,
        __int64 a20,
        __int64 a21,
        __int64 a22,
        __int64 a23,
        __int64 a24,
        __int64 a25,
        __int64 a26,
        __int64 a27,
        __int64 a28,
        __int64 a29,
        __int64 a30,
        __int64 a31,
        __int64 a32,
        __int128 a33,
        __int128 a34,
        __int128 a36,
        __int128 a37,
        __int128 a38,
        __int128 a39,
        __int16 a40,
        char a41,
        __int128 a42,
        __int128 a43,
        __int128 a44,
        __int128 a45,
        __int64 a46,
        __int128 a47,
        __int128 a48,
        char a49,
        char a50,
        __int64 a51,
        __int64 a52,
        __int64 a53,
        __int128 a54)
{
  unsigned __int64 v54; // x26
  char *v55; // x27
  __int64 v57; // x8
  unsigned __int64 v58; // x25
  size_t v59; // x24
  _OWORD *v60; // x23
  unsigned __int8 v61; // w8
  char *v62; // x22
  unsigned __int64 v63; // x20
  size_t v64; // x23
  __int128 *v65; // x20
  __int128 v66; // q0
  char v67; // w8
  unsigned __int64 v68; // x26
  __int128 v69; // q1
  __int128 v70; // q1
  __int128 v71; // q1
  char v72; // w9
  bool v73; // w10
  int8x8_t v74; // x3
  __int128 v75; // q0
  int v76; // w28
  int v77; // w27
  int v78; // w26
  int v79; // w15
  int v80; // w14
  int v81; // w13
  int v82; // w12
  int v83; // w11
  uint8x8_t v84; // d0
  unsigned int v85; // w23
  unsigned int v86; // w8
  __int64 v87; // kr00_8
  int v88; // w9
  __int128 v89; // q1
  char *v90; // x21
  __int128 v91; // q1
  __int128 v92; // q1
  char v93; // w8
  __int128 *v94; // x9
  __int128 v95; // q1
  int8x8_t v96; // x3
  unsigned __int64 v97; // x9
  unsigned __int64 v98; // x22
  unsigned __int64 v99; // x10
  char v100; // w8
  __int128 v101; // q1
  char *v102; // x23
  unsigned __int64 i; // x21
  __int64 v104; // x8
  unsigned __int64 v105; // x0
  __int64 v106; // x1
  unsigned __int64 v107; // x25
  unsigned __int64 v108; // x27
  unsigned __int64 v109; // x24
  __int128 *v110; // x26
  __int128 *v111; // x21
  unsigned __int64 v112; // x8
  __int128 v113; // q1
  uint8x8_t v114; // d0
  unsigned int v115; // w21
  unsigned int v116; // w8
  int v117; // w9
  __int128 v118; // q1
  char *v119; // x23
  __int128 v120; // q1
  __int128 v121; // q1
  char v122; // w8
  __int128 v123; // q0
  int v124; // w9
  int v125; // w9
  char *v126; // x9
  unsigned __int8 v127; // w8
  uint8x8_t v128; // d0
  unsigned int v129; // w21
  int v130; // w9
  __int128 v131; // q1
  char *v132; // x23
  __int128 v133; // q1
  __int128 v134; // q1
  char v135; // w8
  __int128 v136; // q0
  int v137; // w9
  int v138; // w9
  char *v139; // x9
  size_t v140; // x24
  int v141; // w21
  int v142; // w0
  int v143; // w17
  int v144; // w16
  int v145; // w15
  int v146; // w14
  int v147; // w13
  int v148; // w12
  unsigned int v149; // w23
  unsigned int v150; // w8
  int v151; // w9
  __int128 v152; // q1
  char *v153; // x26
  __int128 v154; // q1
  __int128 v155; // q1
  char v156; // w8
  __int128 v157; // q0
  int v158; // w9
  int v159; // w9
  char *v160; // x9
  __int64 v161; // x8
  size_t v162; // x23
  unsigned __int8 v163; // w8
  size_t v164; // x21
  unsigned int v165; // w21
  unsigned int v166; // w8
  __int128 v167; // q1
  char *v168; // x24
  __int128 v169; // q1
  __int128 v170; // q1
  char v171; // w8
  __int128 v172; // q0
  int v173; // w9
  int v174; // w9
  double result; // d0
  int v176; // [xsp+14h] [xbp-22Ch]
  __int64 v177; // [xsp+18h] [xbp-228h]
  __int128 v178; // [xsp+20h] [xbp-220h]
  int v179; // [xsp+24h] [xbp-21Ch]
  __int64 v180; // [xsp+28h] [xbp-218h]
  char *v181; // [xsp+38h] [xbp-208h]
  unsigned __int64 v182; // [xsp+40h] [xbp-200h]
  unsigned __int64 v183; // [xsp+40h] [xbp-200h]
  unsigned __int64 v184; // [xsp+40h] [xbp-200h]
  char *v185; // [xsp+48h] [xbp-1F8h]
  char *v186; // [xsp+48h] [xbp-1F8h]
  _BYTE v187[32]; // [xsp+50h] [xbp-1F0h]
  __int128 v188; // [xsp+50h] [xbp-1F0h]
  __int128 v189; // [xsp+60h] [xbp-1E0h]
  __int128 v190; // [xsp+70h] [xbp-1D0h]
  __int128 v191; // [xsp+80h] [xbp-1C0h]
  _BYTE v192[32]; // [xsp+C0h] [xbp-180h] BYREF
  int8x8_t v193; // [xsp+E0h] [xbp-160h]
  __int128 v194; // [xsp+E8h] [xbp-158h] BYREF
  __int128 v195; // [xsp+F8h] [xbp-148h]
  __int128 v196; // [xsp+108h] [xbp-138h]
  __int128 v197; // [xsp+118h] [xbp-128h]
  __int16 v198; // [xsp+128h] [xbp-118h]
  char v199; // [xsp+12Ah] [xbp-116h]
  __int128 v200; // [xsp+130h] [xbp-110h] BYREF
  __int128 v201; // [xsp+140h] [xbp-100h]
  _BYTE v202[40]; // [xsp+150h] [xbp-F0h]
  __int128 v203; // [xsp+178h] [xbp-C8h]
  __int128 v204; // [xsp+188h] [xbp-B8h]
  char v205; // [xsp+198h] [xbp-A8h]
  char v206; // [xsp+199h] [xbp-A7h]
  _BYTE v207[32]; // [xsp+1B0h] [xbp-90h]

  if ( !a3 )
    goto LABEL_77;
  v54 = a3;
  v55 = a2;
  v57 = *((unsigned __int8 *)a1 + 136);
  if ( !(v57 + ((unsigned __int64)*((unsigned __int8 *)a1 + 137) << 6)) )
    goto LABEL_26;
  if ( 1024 - (v57 + ((unsigned __int64)*((unsigned __int8 *)a1 + 137) << 6)) >= a3 )
    v58 = a3;
  else
    v58 = 1024 - (v57 + ((unsigned __int64)*((unsigned __int8 *)a1 + 137) << 6));
  if ( *((_BYTE *)a1 + 136) )
  {
    if ( 64 - v57 >= v58 )
      v59 = v58;
    else
      v59 = 64 - v57;
    v60 = (__int128 *)((char *)a1 + 72);
    memcpy((char *)a1 + v57 + 72, a2, v59);
    v61 = *((_BYTE *)a1 + 136) + v59;
    *((_BYTE *)a1 + 136) = v61;
    v62 = &v55[v59];
    v63 = v58 - v59;
    if ( v58 == v59 )
      goto LABEL_17;
    blake3_compress_in_place();
    ++*((_BYTE *)a1 + 137);
    *((_BYTE *)a1 + 136) = 0;
    *v60 = 0u;
    *(__int128 *)((char *)a1 + 88) = 0u;
    *(__int128 *)((char *)a1 + 104) = 0u;
    *(__int128 *)((char *)a1 + 120) = 0u;
  }
  else
  {
    v63 = v58;
    v62 = a2;
  }
  if ( v63 < 0x41 )
  {
    v61 = 0;
  }
  else
  {
    do
    {
      blake3_compress_in_place();
      ++*((_BYTE *)a1 + 137);
      v62 += 64;
      v63 -= 64LL;
    }
    while ( v63 > 0x40 );
    v61 = *((_BYTE *)a1 + 136);
  }
LABEL_17:
  if ( 64 - (unsigned __int64)v61 >= v63 )
    v64 = v63;
  else
    v64 = 64LL - v61;
  v65 = (__int128 *)((char *)a1 + 72);
  memcpy((char *)a1 + v61 + 72, v62, v64);
  v67 = *((_BYTE *)a1 + 136) + v64;
  *((_BYTE *)a1 + 136) = v67;
  v68 = v54 - v58;
  if ( !v68 )
    goto LABEL_77;
  v69 = a1[3];
  *(_OWORD *)v192 = a1[2];
  *(_OWORD *)&v192[16] = v69;
  v70 = *(__int128 *)((char *)a1 + 88);
  v194 = *v65;
  v195 = v70;
  v71 = *(__int128 *)((char *)a1 + 120);
  v196 = *(__int128 *)((char *)a1 + 104);
  v182 = v68;
  v185 = &v55[v58];
  v72 = *((_BYTE *)a1 + 138);
  v73 = *((_BYTE *)a1 + 137) == 0;
  v74 = (int8x8_t)a1[4];
  v197 = v71;
  LOBYTE(v198) = v67;
  v193 = v74;
  HIBYTE(v198) = v72 | v73 | 2;
  v75 = a1[3];
  v200 = *(_OWORD *)v192;
  v201 = v75;
  blake3_compress_in_place();
  v76 = *(_DWORD *)v192;
  v77 = *(_DWORD *)&v192[4];
  v78 = *(_DWORD *)&v192[8];
  v79 = *(_DWORD *)&v192[12];
  v80 = v201;
  v81 = DWORD1(v201);
  v82 = DWORD2(v201);
  v83 = HIDWORD(v201);
  v84 = (uint8x8_t)vcnt_s8((int8x8_t)a1[4]);
  v84.i16[0] = vaddlv_u8(v84);
  v85 = v84.i32[0];
  v86 = *((unsigned __int8 *)a1 + 144);
  if ( v84.i32[0] < v86 )
  {
    v179 = *(_DWORD *)&v192[12];
    v87 = *((_QWORD *)&v201 + 1);
    v180 = v201;
    v88 = *((unsigned __int8 *)a1 + 144);
    do
    {
      v89 = a1[1];
      v90 = (char *)&a1[2 * v88 + 9] + 1;
      v200 = *a1;
      v201 = v89;
      v91 = *((_OWORD *)v90 - 3);
      *(_OWORD *)&v202[8] = *((_OWORD *)v90 - 4);
      *(_OWORD *)&v202[24] = v91;
      v92 = *((_OWORD *)v90 - 1);
      v203 = *((_OWORD *)v90 - 2);
      v93 = *((_BYTE *)a1 + 138);
      v204 = v92;
      v205 = 64;
      *(_QWORD *)v202 = 0;
      v206 = v93 | 4;
      *(_OWORD *)v187 = *a1;
      *(_OWORD *)&v187[16] = a1[1];
      blake3_compress_in_place();
      *((_QWORD *)v90 - 8) = *(_QWORD *)v187;
      *(_OWORD *)(v90 - 56) = *(_OWORD *)&v187[8];
      *((_DWORD *)v90 - 10) = *(_DWORD *)&v187[24];
      *((_DWORD *)v90 - 9) = *(_DWORD *)&v187[28];
      LOBYTE(v86) = *((_BYTE *)a1 + 144) - 1;
      *((_BYTE *)a1 + 144) = v86;
      v88 = (unsigned __int8)v86;
    }
    while ( v85 < (unsigned __int8)v86 );
    v83 = HIDWORD(v87);
    v81 = HIDWORD(v180);
    v82 = v87;
    v79 = v179;
    v80 = v180;
  }
  v94 = &a1[2 * (unsigned __int8)v86];
  *(_DWORD *)((char *)v94 + 145) = v76;
  *(_DWORD *)((char *)v94 + 149) = v77;
  *(_DWORD *)((char *)v94 + 153) = v78;
  *(_DWORD *)((char *)v94 + 157) = v79;
  *(_DWORD *)((char *)v94 + 161) = v80;
  *(_DWORD *)((char *)v94 + 165) = v81;
  *(_DWORD *)((char *)v94 + 169) = v82;
  *(_DWORD *)((char *)v94 + 173) = v83;
  *((_BYTE *)a1 + 144) = v86 + 1;
  ++*((_QWORD *)a1 + 8);
  *v65 = 0u;
  *(__int128 *)((char *)a1 + 88) = 0u;
  *(__int128 *)((char *)a1 + 104) = 0u;
  *(__int128 *)((char *)a1 + 120) = 0u;
  v66 = *a1;
  v95 = a1[1];
  a1[2] = *a1;
  a1[3] = v95;
  *((_WORD *)a1 + 68) = 0;
  v54 = v182;
  v55 = v185;
LABEL_26:
  if ( v54 >= 0x401 )
  {
    v181 = (char *)a1 + 145;
    v96 = (int8x8_t)a1[4];
    do
    {
      v97 = 1LL << ((unsigned __int8)__clz(v54 | 1) ^ 0x3Fu);
      do
      {
        v98 = v97;
        v99 = v97 - 1;
        v97 >>= 1;
      }
      while ( (v99 & (*(_QWORD *)&v96 << 10)) != 0 );
      if ( v98 > 0x400 )
      {
        v105 = sub_1002470D8(v55, v98, a1);
        if ( v105 >= 5 )
          sub_100521F5C(v105, v106);
        v107 = v105;
        v183 = v54;
        v186 = v55;
        if ( v105 >= 3 )
        {
          do
          {
            v108 = 0;
            v109 = 0;
            v110 = &v200;
            v111 = (__int128 *)v192;
            v112 = v107;
            do
            {
              *(_QWORD *)&v207[8 * v109++] = v110;
              v110 += 4;
              v111 += 2;
              v108 += 2LL;
              v112 -= 2LL;
            }
            while ( v112 > 1 );
            blake3_hash_many();
            if ( v108 < v107 )
            {
              v113 = v110[1];
              *v111 = *v110;
              v111[1] = v113;
              ++v109;
            }
            __memcpy_chk(&v200, v192, 32 * v109, 128);
            v107 = v109;
          }
          while ( v109 > 2 );
        }
        v188 = v200;
        v189 = v201;
        v190 = *(_OWORD *)v202;
        v191 = *(_OWORD *)&v202[16];
        v114 = (uint8x8_t)vcnt_s8((int8x8_t)a1[4]);
        v114.i16[0] = vaddlv_u8(v114);
        v115 = v114.i32[0];
        v116 = *((unsigned __int8 *)a1 + 144);
        v54 = v183;
        if ( v114.i32[0] < v116 )
        {
          v117 = *((unsigned __int8 *)a1 + 144);
          do
          {
            v118 = a1[1];
            v119 = &v181[32 * v117];
            v200 = *a1;
            v201 = v118;
            v120 = *((_OWORD *)v119 - 3);
            *(_OWORD *)&v202[8] = *((_OWORD *)v119 - 4);
            *(_OWORD *)&v202[24] = v120;
            v121 = *((_OWORD *)v119 - 1);
            v203 = *((_OWORD *)v119 - 2);
            v122 = *((_BYTE *)a1 + 138);
            v204 = v121;
            v205 = 64;
            *(_QWORD *)v202 = 0;
            v206 = v122 | 4;
            v123 = a1[1];
            *(_OWORD *)v192 = *a1;
            *(_OWORD *)&v192[16] = v123;
            blake3_compress_in_place();
            v124 = *(_DWORD *)&v192[4];
            *((_DWORD *)v119 - 16) = *(_DWORD *)v192;
            *((_DWORD *)v119 - 15) = v124;
            *(_OWORD *)(v119 - 56) = *(_OWORD *)&v192[8];
            v125 = *(_DWORD *)&v192[28];
            *((_DWORD *)v119 - 10) = *(_DWORD *)&v192[24];
            *((_DWORD *)v119 - 9) = v125;
            LOBYTE(v116) = *((_BYTE *)a1 + 144) - 1;
            *((_BYTE *)a1 + 144) = v116;
            v117 = (unsigned __int8)v116;
          }
          while ( v115 < (unsigned __int8)v116 );
        }
        v126 = &v181[32 * (unsigned __int8)v116];
        *(_OWORD *)v126 = v188;
        *((_OWORD *)v126 + 1) = v189;
        v127 = v116 + 1;
        *((_BYTE *)a1 + 144) = v127;
        v128 = (uint8x8_t)vcnt_s8((int8x8_t)(*((_QWORD *)a1 + 8) + (v98 >> 11)));
        v128.i16[0] = vaddlv_u8(v128);
        v129 = v128.i32[0];
        v55 = v186;
        if ( v128.i32[0] < (unsigned int)v127 )
        {
          v130 = v127;
          do
          {
            v131 = a1[1];
            v132 = &v181[32 * v130];
            v200 = *a1;
            v201 = v131;
            v133 = *((_OWORD *)v132 - 3);
            *(_OWORD *)&v202[8] = *((_OWORD *)v132 - 4);
            *(_OWORD *)&v202[24] = v133;
            v134 = *((_OWORD *)v132 - 1);
            v203 = *((_OWORD *)v132 - 2);
            v135 = *((_BYTE *)a1 + 138);
            v204 = v134;
            v205 = 64;
            *(_QWORD *)v202 = 0;
            v206 = v135 | 4;
            v136 = a1[1];
            *(_OWORD *)v192 = *a1;
            *(_OWORD *)&v192[16] = v136;
            blake3_compress_in_place();
            v137 = *(_DWORD *)&v192[4];
            *((_DWORD *)v132 - 16) = *(_DWORD *)v192;
            *((_DWORD *)v132 - 15) = v137;
            *(_OWORD *)(v132 - 56) = *(_OWORD *)&v192[8];
            v138 = *(_DWORD *)&v192[28];
            *((_DWORD *)v132 - 10) = *(_DWORD *)&v192[24];
            *((_DWORD *)v132 - 9) = v138;
            v127 = *((_BYTE *)a1 + 144) - 1;
            *((_BYTE *)a1 + 144) = v127;
            v130 = v127;
          }
          while ( v129 < v127 );
        }
        v139 = &v181[32 * v127];
        *(_QWORD *)&v66 = v190;
        *(_OWORD *)v139 = v190;
        *((_OWORD *)v139 + 1) = v191;
        *((_BYTE *)a1 + 144) = v127 + 1;
      }
      else
      {
        v100 = *((_BYTE *)a1 + 138);
        v101 = a1[1];
        *(_OWORD *)v192 = *a1;
        *(_OWORD *)&v192[16] = v101;
        v194 = 0u;
        v195 = 0u;
        v196 = 0u;
        v197 = 0u;
        v198 = 0;
        v199 = v100;
        v193 = v96;
        if ( v98 < 0x41 )
        {
          v104 = 0;
          i = v98;
          v102 = v55;
        }
        else
        {
          v102 = v55;
          for ( i = v98; i > 0x40; i -= 64LL )
          {
            blake3_compress_in_place();
            ++HIBYTE(v198);
            v102 += 64;
          }
          v104 = (unsigned __int8)v198;
        }
        if ( 64 - v104 >= i )
          v140 = i;
        else
          v140 = 64 - v104;
        memcpy((char *)&v194 + v104, v102, v140);
        LOBYTE(v198) = v198 + v140;
        v200 = *(_OWORD *)v192;
        v201 = *(_OWORD *)&v192[16];
        blake3_compress_in_place();
        v141 = v200;
        v142 = DWORD1(v200);
        v143 = DWORD2(v200);
        v144 = HIDWORD(v200);
        v145 = v201;
        v146 = DWORD1(v201);
        v147 = DWORD2(v201);
        v148 = HIDWORD(v201);
        *(int8x8_t *)&v66 = vcnt_s8(v193);
        LOWORD(v66) = vaddlv_u8(*(uint8x8_t *)&v66);
        v149 = v66;
        v150 = *((unsigned __int8 *)a1 + 144);
        if ( (unsigned int)v66 < v150 )
        {
          v176 = DWORD1(v200);
          v177 = *((_QWORD *)&v200 + 1);
          v178 = v201;
          v184 = v54;
          v151 = *((unsigned __int8 *)a1 + 144);
          do
          {
            v152 = a1[1];
            v153 = &v181[32 * v151];
            v200 = *a1;
            v201 = v152;
            v154 = *((_OWORD *)v153 - 3);
            *(_OWORD *)&v202[8] = *((_OWORD *)v153 - 4);
            *(_OWORD *)&v202[24] = v154;
            v155 = *((_OWORD *)v153 - 1);
            v203 = *((_OWORD *)v153 - 2);
            v156 = *((_BYTE *)a1 + 138);
            v204 = v155;
            v205 = 64;
            *(_QWORD *)v202 = 0;
            v206 = v156 | 4;
            v157 = a1[1];
            *(_OWORD *)v207 = *a1;
            *(_OWORD *)&v207[16] = v157;
            blake3_compress_in_place();
            v158 = *(_DWORD *)&v207[4];
            *((_DWORD *)v153 - 16) = *(_DWORD *)v207;
            *((_DWORD *)v153 - 15) = v158;
            *(_QWORD *)&v66 = *(_QWORD *)&v207[8];
            *(_OWORD *)(v153 - 56) = *(_OWORD *)&v207[8];
            v159 = *(_DWORD *)&v207[28];
            *((_DWORD *)v153 - 10) = *(_DWORD *)&v207[24];
            *((_DWORD *)v153 - 9) = v159;
            LOBYTE(v150) = *((_BYTE *)a1 + 144) - 1;
            *((_BYTE *)a1 + 144) = v150;
            v151 = (unsigned __int8)v150;
          }
          while ( v149 < (unsigned __int8)v150 );
          v54 = v184;
          v147 = DWORD2(v178);
          v148 = HIDWORD(v178);
          v145 = v178;
          v146 = DWORD1(v178);
          v143 = v177;
          v144 = HIDWORD(v177);
          v142 = v176;
        }
        v160 = &v181[32 * (unsigned __int8)v150];
        *(_DWORD *)v160 = v141;
        *((_DWORD *)v160 + 1) = v142;
        *((_DWORD *)v160 + 2) = v143;
        *((_DWORD *)v160 + 3) = v144;
        *((_DWORD *)v160 + 4) = v145;
        *((_DWORD *)v160 + 5) = v146;
        *((_DWORD *)v160 + 6) = v147;
        *((_DWORD *)v160 + 7) = v148;
        *((_BYTE *)a1 + 144) = v150 + 1;
      }
      v96 = (int8x8_t)(*((_QWORD *)a1 + 8) + (v98 >> 10));
      *((int8x8_t *)a1 + 8) = v96;
      v55 += v98;
      v54 -= v98;
    }
    while ( v54 > 0x400 );
  }
  if ( v54 )
  {
    v161 = *((unsigned __int8 *)a1 + 136);
    if ( *((_BYTE *)a1 + 136) )
    {
      if ( 64 - v161 >= v54 )
        v162 = v54;
      else
        v162 = 64 - v161;
      memcpy((char *)a1 + v161 + 72, v55, v162);
      v163 = *((_BYTE *)a1 + 136) + v162;
      *((_BYTE *)a1 + 136) = v163;
      v55 += v162;
      v54 -= v162;
      if ( !v54 )
        goto LABEL_70;
      blake3_compress_in_place();
      ++*((_BYTE *)a1 + 137);
      *((_BYTE *)a1 + 136) = 0;
      *(__int128 *)((char *)a1 + 72) = 0u;
      *(__int128 *)((char *)a1 + 88) = 0u;
      *(__int128 *)((char *)a1 + 104) = 0u;
      *(__int128 *)((char *)a1 + 120) = 0u;
    }
    if ( v54 < 0x41 )
    {
      v163 = 0;
    }
    else
    {
      do
      {
        blake3_compress_in_place();
        ++*((_BYTE *)a1 + 137);
        v55 += 64;
        v54 -= 64LL;
      }
      while ( v54 > 0x40 );
      v163 = *((_BYTE *)a1 + 136);
    }
LABEL_70:
    if ( 64 - (unsigned __int64)v163 >= v54 )
      v164 = v54;
    else
      v164 = 64LL - v163;
    memcpy((char *)a1 + v163 + 72, v55, v164);
    *((_BYTE *)a1 + 136) += v164;
    *(int8x8_t *)&v66 = vcnt_s8((int8x8_t)a1[4]);
    LOWORD(v66) = vaddlv_u8(*(uint8x8_t *)&v66);
    v165 = v66;
    v166 = *((unsigned __int8 *)a1 + 144);
    if ( (unsigned int)v66 < v166 )
    {
      do
      {
        v167 = a1[1];
        v168 = (char *)&a1[2 * (int)v166 + 9] + 1;
        v200 = *a1;
        v201 = v167;
        v169 = *((_OWORD *)v168 - 3);
        *(_OWORD *)&v202[8] = *((_OWORD *)v168 - 4);
        *(_OWORD *)&v202[24] = v169;
        v170 = *((_OWORD *)v168 - 1);
        v203 = *((_OWORD *)v168 - 2);
        v171 = *((_BYTE *)a1 + 138);
        v204 = v170;
        v205 = 64;
        *(_QWORD *)v202 = 0;
        v206 = v171 | 4;
        v172 = a1[1];
        *(_OWORD *)v192 = *a1;
        *(_OWORD *)&v192[16] = v172;
        blake3_compress_in_place();
        v173 = *(_DWORD *)&v192[4];
        *((_DWORD *)v168 - 16) = *(_DWORD *)v192;
        *((_DWORD *)v168 - 15) = v173;
        *(_QWORD *)&v66 = *(_QWORD *)&v192[8];
        *(_OWORD *)(v168 - 56) = *(_OWORD *)&v192[8];
        v174 = *(_DWORD *)&v192[28];
        *((_DWORD *)v168 - 10) = *(_DWORD *)&v192[24];
        *((_DWORD *)v168 - 9) = v174;
        LOBYTE(v174) = *((_BYTE *)a1 + 144) - 1;
        *((_BYTE *)a1 + 144) = v174;
        v166 = (unsigned __int8)v174;
      }
      while ( v165 < (unsigned __int8)v174 );
    }
  }
LABEL_77:
  *(_QWORD *)&result = v66;
  return result;
}
