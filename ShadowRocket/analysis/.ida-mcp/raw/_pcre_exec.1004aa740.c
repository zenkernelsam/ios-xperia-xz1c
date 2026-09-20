// _pcre_exec @ 0x1004aa740
__int64 __fastcall pcre_exec(
        __int64 a1,
        __int64 *a2,
        unsigned __int64 a3,
        __int64 a4,
        unsigned int a5,
        unsigned int a6,
        unsigned __int64 a7,
        int a8,
        double a9,
        int32x4_t a10)
{
  unsigned int v14; // w23
  __int64 v19; // x26
  unsigned __int8 *v20; // x27
  int v21; // w8
  int valid; // w0
  bool v23; // cc
  unsigned __int64 v24; // x11
  __int64 v25; // x8
  unsigned int v26; // w9
  unsigned int v27; // w10
  char *v28; // x12
  __int64 v29; // x14
  unsigned __int64 v30; // x13
  unsigned int v31; // w15
  char *v32; // x11
  unsigned __int32 v33; // w12
  unsigned __int8 *v34; // x13
  int8x16_t v35; // q1
  int8x16_t v36; // q0
  unsigned int v37; // w8
  unsigned int v38; // w8
  unsigned int v39; // w9
  char v40; // w8
  int v41; // w8
  __int64 v42; // x8
  bool v43; // cc
  char v44; // w9
  __int64 v45; // x26
  _DWORD *v46; // x0
  signed __int64 v47; // x8
  __int64 v48; // x10
  __int64 v49; // x8
  char *v50; // x8
  char *i; // x9
  int v52; // w10
  int v53; // w11
  __int64 v54; // x14
  __int64 v55; // x9
  unsigned __int8 *v56; // x28
  unsigned __int8 *v57; // x14
  unsigned __int64 v58; // x2
  int is_newline; // w0
  unsigned __int8 *v60; // x8
  signed __int64 v61; // x8
  int v62; // w0
  int v63; // w0
  char v64; // t1
  int v65; // w0
  signed __int64 v66; // x8
  int v67; // w9
  unsigned __int8 *v70; // x28
  unsigned __int8 *v71; // x8
  unsigned __int8 *v72; // x11
  int v73; // w9
  unsigned __int8 *v75; // x0
  unsigned __int8 *v76; // x11
  unsigned __int32 v77; // w10
  __int64 v78; // x8
  int v79; // w0
  __int64 v81; // x8
  bool v82; // zf
  int v83; // w10
  int v84; // w9
  int v85; // w9
  _DWORD *v86; // x0
  unsigned __int64 v87; // x9
  const double *v88; // x8
  int64x2_t v89; // q1
  unsigned __int64 v90; // [xsp+8h] [xbp-218h]
  char v91; // [xsp+14h] [xbp-20Ch]
  int v92; // [xsp+18h] [xbp-208h]
  __int64 v93; // [xsp+20h] [xbp-200h]
  __int64 v94; // [xsp+28h] [xbp-1F8h]
  int v95; // [xsp+38h] [xbp-1E8h]
  int v96; // [xsp+40h] [xbp-1E0h]
  __int16 v97; // [xsp+44h] [xbp-1DCh]
  int v98; // [xsp+48h] [xbp-1D8h]
  char v99; // [xsp+4Ch] [xbp-1D4h]
  unsigned __int8 *v100; // [xsp+50h] [xbp-1D0h]
  __int64 v101; // [xsp+58h] [xbp-1C8h]
  char v102; // [xsp+60h] [xbp-1C0h]
  int v103; // [xsp+64h] [xbp-1BCh]
  unsigned __int8 *v104; // [xsp+68h] [xbp-1B8h]
  __int64 v105; // [xsp+70h] [xbp-1B0h]
  int v106; // [xsp+7Ch] [xbp-1A4h]
  unsigned __int8 *v107; // [xsp+80h] [xbp-1A0h]
  unsigned __int32 v108; // [xsp+8Ch] [xbp-194h]
  unsigned __int8 *v109; // [xsp+90h] [xbp-190h]
  __int32 v110; // [xsp+ACh] [xbp-174h] BYREF
  __int64 v111; // [xsp+B0h] [xbp-170h] BYREF
  int64x2_t v112; // [xsp+B8h] [xbp-168h]
  void *v113; // [xsp+C8h] [xbp-158h]
  unsigned int v114; // [xsp+D0h] [xbp-150h]
  int v115; // [xsp+D4h] [xbp-14Ch]
  __int64 v116; // [xsp+D8h] [xbp-148h]
  unsigned int v117; // [xsp+E0h] [xbp-140h]
  unsigned int v118; // [xsp+E4h] [xbp-13Ch]
  int v119; // [xsp+E8h] [xbp-138h]
  int v120; // [xsp+ECh] [xbp-134h]
  __int64 v121; // [xsp+F0h] [xbp-130h]
  __int16 v122; // [xsp+F8h] [xbp-128h]
  char *v123; // [xsp+100h] [xbp-120h]
  char *v124; // [xsp+108h] [xbp-118h]
  char *v125; // [xsp+110h] [xbp-110h]
  int8x8_t v126; // [xsp+118h] [xbp-108h]
  int v127; // [xsp+120h] [xbp-100h]
  int8x16_t v128; // [xsp+124h] [xbp-FCh]
  _BOOL4 v129; // [xsp+134h] [xbp-ECh]
  int v130; // [xsp+138h] [xbp-E8h]
  unsigned int v131; // [xsp+13Ch] [xbp-E4h]
  int v132; // [xsp+140h] [xbp-E0h]
  __int64 v133; // [xsp+148h] [xbp-D8h]
  unsigned __int64 v134; // [xsp+150h] [xbp-D0h] BYREF
  unsigned __int64 v135; // [xsp+158h] [xbp-C8h]
  int64x2_t v136; // [xsp+160h] [xbp-C0h]
  unsigned __int8 *v137; // [xsp+170h] [xbp-B0h]
  int v138; // [xsp+178h] [xbp-A8h]
  int v139; // [xsp+17Ch] [xbp-A4h]
  int v140; // [xsp+180h] [xbp-A0h]
  unsigned int v141; // [xsp+184h] [xbp-9Ch]
  int v142; // [xsp+188h] [xbp-98h]
  __int64 v143; // [xsp+1A0h] [xbp-80h]
  __int64 v144; // [xsp+1A8h] [xbp-78h]
  __int64 v145; // [xsp+1B0h] [xbp-70h]
  __int64 v146; // [xsp+1B8h] [xbp-68h]

  v14 = a4;
  if ( !a3 && !a1 && !a2 && (_DWORD)a4 == -999 && a5 == -999 )
    return sub_1004AB5CC(0, 0, 0, 0, 0, 0, 0);
  if ( (a6 & 0xE20F5A6F) == 0 )
  {
    v19 = 4294967294LL;
    if ( !a1 || !a3 || !a7 && a8 > 0 )
      return v19;
    if ( a8 < 0 )
      return 4294967281LL;
    if ( (a4 & 0x80000000) != 0 )
      return 4294967264LL;
    if ( a5 > (unsigned int)a4 )
      return 4294967272LL;
    if ( *(_DWORD *)a1 != 1346589253 )
    {
      if ( *(_DWORD *)a1 == 1163019088 )
        return 4294967267LL;
      else
        return 4294967292LL;
    }
    if ( (*(_BYTE *)(a1 + 12) & 1) == 0 )
      return 4294967268LL;
    v20 = (unsigned __int8 *)(a3 + (int)a5);
    v104 = v20;
    v106 = *(_DWORD *)(a1 + 8) & 0x800;
    v21 = (a6 >> 15) & 1;
    if ( (a6 & 0x8000000) != 0 )
      v21 = 2;
    v127 = (*(_DWORD *)(a1 + 8) >> 11) & 1;
    v138 = v21;
    if ( (a6 & 0x2000) == 0 && v106 )
    {
      valid = _pcre_valid_utf(a3, a4, &v110);
      if ( valid )
      {
        if ( (unsigned int)a8 >= 2 )
        {
          *(_DWORD *)a7 = v110;
          *(_DWORD *)(a7 + 4) = valid;
        }
        v23 = v138 > 1 && valid < 6;
        if ( v23 )
          return 4294967271LL;
        else
          return 4294967286LL;
      }
      if ( a5 && a5 < v14 && (*v20 & 0xC0) == 0x80 )
        return 4294967285LL;
    }
    v24 = 10000000;
    v25 = a1 + *(unsigned __int16 *)(a1 + 34);
    v121 = v25;
    v26 = *(unsigned __int16 *)(a1 + 38);
    v27 = *(unsigned __int16 *)(a1 + 36);
    v117 = v26;
    v118 = v27;
    v112 = vdupq_n_s64(0x989680u);
    v144 = 0;
    v28 = *(char **)(a1 + 48);
    if ( !a2 )
    {
      v101 = 0;
      v30 = 10000000;
      goto LABEL_53;
    }
    v29 = *a2;
    if ( (*a2 & 1) != 0 )
      v101 = a2[1];
    else
      v101 = 0;
    v30 = 10000000;
    if ( (v29 & 2) != 0 )
    {
      v30 = a2[2];
      v112.i64[0] = v30;
      if ( (v29 & 0x10) == 0 )
      {
LABEL_50:
        if ( (v29 & 4) == 0 )
          goto LABEL_51;
        goto LABEL_79;
      }
    }
    else if ( (v29 & 0x10) == 0 )
    {
      goto LABEL_50;
    }
    v24 = a2[5];
    v112.i64[1] = v24;
    if ( (v29 & 4) == 0 )
    {
LABEL_51:
      if ( (v29 & 8) != 0 )
LABEL_52:
        v28 = (char *)a2[4];
LABEL_53:
      v31 = *(_DWORD *)(a1 + 12);
      if ( (v31 & 0x2000) != 0 && v30 > *(unsigned int *)(a1 + 16) )
        v112.i64[0] = *(unsigned int *)(a1 + 16);
      if ( (v31 & 0x4000) != 0 && v24 > *(unsigned int *)(a1 + 20) )
        v112.i64[1] = *(unsigned int *)(a1 + 20);
      v32 = (char *)&_pcre_default_tables;
      if ( v28 )
        v32 = v28;
      v33 = *(_DWORD *)(a1 + 8);
      v133 = v25 + v27 * (unsigned __int64)v26;
      v134 = a3;
      v34 = (unsigned __int8 *)(a3 + v14);
      v135 = (unsigned __int64)v34;
      v120 = 0;
      a10.i64[0] = __PAIR64__(a6, v33);
      v35 = (int8x16_t)vzip1q_s32(a10, a10);
      v35.i32[2] = v33;
      v126 = vand_s8(
               (int8x8_t)vshl_u32((uint32x2_t)vdup_n_s32(a6), (uint32x2_t)0xFFFFFFF8FFFFFFF9LL),
               (int8x8_t)0x100000001LL);
      v36 = (int8x16_t)vshlq_u32((uint32x4_t)v35, (uint32x4_t)xmmword_100671700);
      v35.i64[0] = 0x100000001LL;
      v35.i64[1] = 0x100000001LL;
      v128 = vandq_s8(v36, v35);
      v129 = (a6 & 0xF0000000) != 0;
      v130 = 0;
      v143 = 0;
      v145 = 0;
      v146 = 0;
      v141 = a5;
      v132 = (v31 >> 12) & 1;
      v123 = v32;
      v124 = v32 + 256;
      v125 = v32 + 832;
      v37 = (a6 >> 23) & 3;
      if ( v37 > 1 )
      {
        if ( v37 != 2 )
          return 4294967273LL;
      }
      else
      {
        if ( v37 )
          goto LABEL_67;
        if ( (v33 & 0x1800000) != 0 )
        {
          v37 = (v33 >> 23) & 1;
          goto LABEL_67;
        }
      }
      v37 = 0;
LABEL_67:
      v97 = v31;
      v131 = v37;
      if ( (a6 & 0x700000) != 0 )
        v38 = a6;
      else
        v38 = v33;
      v39 = (v38 >> 20) & 7;
      v19 = 4294967273LL;
      if ( v39 > 2 )
      {
        if ( v39 == 3 )
        {
          v116 = 0x200000000LL;
          v122 = 2573;
        }
        else
        {
          if ( v39 == 4 )
          {
            v41 = 1;
          }
          else
          {
            if ( v39 != 5 )
              return v19;
            v41 = 2;
          }
          LODWORD(v116) = v41;
        }
      }
      else
      {
        v40 = 10;
        if ( v39 == 1 )
          v40 = 13;
        v116 = (__int64)&_mh_execute_header;
        LOBYTE(v122) = v40;
      }
      if ( (v31 & 0x200) != 0 && v138 )
        return 4294967283LL;
      v42 = *(unsigned __int16 *)(a1 + 32);
      if ( *(_WORD *)(a1 + 32) )
        v43 = a8 / 3u > (unsigned int)v42;
      else
        v43 = 1;
      v44 = v43;
      v91 = v44;
      v108 = v33;
      v90 = (1431655766 * (unsigned __int64)(6 * (a8 / 3u))) >> 32;
      if ( v43 )
      {
        v113 = (void *)a7;
        v114 = 3 * (a8 / 3u);
        v115 = (1431655766 * (unsigned __int64)(6 * (a8 / 3u))) >> 32;
        LODWORD(v45) = v114;
        v46 = (_DWORD *)a7;
        v140 = 0;
        if ( !a7 )
          goto LABEL_109;
      }
      else
      {
        v45 = 3 * v42 + 3;
        v46 = pcre_malloc(4 * v45);
        v113 = v46;
        if ( !v46 )
          return 4294967290LL;
        v114 = v45;
        v115 = (1431655766 * (unsigned __int64)(unsigned int)(2 * v45)) >> 32;
        v140 = 0;
        v33 = v108;
        v34 = (unsigned __int8 *)(a3 + v14);
      }
      v47 = (unsigned int)v45 - (unsigned __int64)*(unsigned __int16 *)(a1 + 30);
      v48 = 4 * v47;
      v23 = v47 < 2;
      v49 = 8;
      if ( !v23 )
        v49 = v48;
      v50 = (char *)v46 + v49;
      for ( i = (char *)&v46[(unsigned int)v45 - 1]; i >= v50; i -= 4 )
        *(_DWORD *)i = -1;
      if ( a8 >= 1 )
      {
        *v46 = -1;
        if ( a8 != 1 )
          v46[1] = -1;
      }
LABEL_109:
      v52 = *(_DWORD *)(a1 + 12);
      v102 = v33 | a6;
      v99 = v52;
      if ( ((v33 | a6) & 0x10) != 0 )
      {
        v53 = 0;
        v105 = 0;
        LODWORD(v54) = 0;
        v98 = 1;
      }
      else if ( (v52 & 0x10) != 0 )
      {
        v54 = *(unsigned __int8 *)(a1 + 24);
        v105 = 0;
        v98 = 0;
        if ( (v52 & 0x20) != 0 )
          v53 = (unsigned __int8)v124[v54];
        else
          v53 = *(unsigned __int8 *)(a1 + 24);
      }
      else
      {
        v105 = 0;
        v53 = 0;
        v98 = 1;
        if ( (v97 & 0x100) != 0 )
        {
          LODWORD(v54) = 0;
        }
        else
        {
          LODWORD(v54) = 0;
          if ( v101 )
          {
            v53 = 0;
            LODWORD(v54) = 0;
            v55 = v101 + 8;
            if ( (*(_BYTE *)(v101 + 4) & 1) == 0 )
              v55 = 0;
            v105 = v55;
            v98 = 1;
          }
        }
      }
      v95 = v54;
      v96 = v53;
      v100 = v20 - 1;
      if ( (v52 & 0x40) != 0 )
      {
        v92 = *(unsigned __int8 *)(a1 + 26);
        if ( (v52 & 0x80) != 0 )
          v103 = (unsigned __int8)v124[*(unsigned __int8 *)(a1 + 26)];
        else
          v103 = *(unsigned __int8 *)(a1 + 26);
      }
      else
      {
        v92 = 0;
        v103 = 0;
      }
      v109 = 0;
      v107 = 0;
      v93 = (int)a5;
      v94 = v98 ^ 1u;
      while ( 1 )
      {
        v56 = v34;
        if ( (v33 & 0x40000) == 0 )
          goto LABEL_124;
        v58 = v135;
        if ( !v106 )
          break;
        v56 = v20;
        if ( (unsigned __int64)v20 < v135 )
        {
          v56 = v20;
          do
          {
            if ( (_DWORD)v116 )
            {
              is_newline = _pcre_is_newline(v56);
              v34 = (unsigned __int8 *)(a3 + v14);
              if ( is_newline )
                break;
            }
            else if ( (unsigned __int64)v56 <= v58 - SHIDWORD(v116)
                   && *v56 == (unsigned __int8)v122
                   && (HIDWORD(v116) == 1 || v56[1] == HIBYTE(v122)) )
            {
              break;
            }
            v60 = v56 + 1;
            do
            {
              v56 = v60;
              if ( v60 >= v34 )
                break;
              ++v60;
            }
            while ( (*v56 & 0xC0) == 0x80 );
            v58 = v135;
          }
          while ( (unsigned __int64)v56 < v135 );
        }
LABEL_124:
        if ( ((*(_DWORD *)(a1 + 8) | a6) & 0x4000000) != 0 )
          goto LABEL_203;
        if ( (v98 & 1) == 0 )
        {
          if ( v95 == v96 )
          {
            if ( v20 < v56 )
            {
              v61 = v56 - v20;
              while ( *v20 != v96 )
              {
                ++v20;
                if ( !--v61 )
                  goto LABEL_195;
              }
            }
          }
          else if ( v20 < v56 )
          {
            v66 = v56 - v20;
            while ( 1 )
            {
              v67 = *v20;
              if ( v67 == v95 || v67 == v96 )
                break;
              ++v20;
              if ( !--v66 )
              {
LABEL_195:
                v57 = v56;
                goto LABEL_204;
              }
            }
          }
          goto LABEL_203;
        }
        if ( (v97 & 0x100) != 0 )
        {
          if ( (unsigned __int64)v20 <= v134 + v93 )
            goto LABEL_203;
          if ( v106 )
          {
            if ( v20 >= v56 )
              goto LABEL_197;
LABEL_166:
            if ( (_DWORD)v116 )
            {
              if ( (unsigned __int64)v20 > v134 )
              {
                v63 = _pcre_was_newline(v20);
                v34 = (unsigned __int8 *)(a3 + v14);
                if ( v63 )
                  goto LABEL_197;
              }
LABEL_174:
              ++v20;
              while ( v20 < v56 )
              {
                v64 = *v20++;
                if ( (v64 & 0xC0) != 0x80 )
                {
                  --v20;
                  goto LABEL_166;
                }
              }
              goto LABEL_197;
            }
            if ( (unsigned __int64)v20 < v134 + SHIDWORD(v116) || v20[-SHIDWORD(v116)] != (unsigned __int8)v122 )
              goto LABEL_174;
            if ( HIDWORD(v116) == 1 )
            {
              v34 = (unsigned __int8 *)(a3 + v14);
              goto LABEL_197;
            }
            v34 = (unsigned __int8 *)(a3 + v14);
            if ( v20[-SHIDWORD(v116) + 1] != HIBYTE(v122) )
              goto LABEL_174;
          }
          else
          {
            while ( v20 < v56 )
            {
              if ( (_DWORD)v116 )
              {
                if ( (unsigned __int64)v20 > v134 )
                {
                  v65 = _pcre_was_newline(v20);
                  v34 = (unsigned __int8 *)(a3 + v14);
                  if ( v65 )
                    break;
                }
              }
              else if ( (unsigned __int64)v20 >= v134 + SHIDWORD(v116)
                     && v20[-SHIDWORD(v116)] == (unsigned __int8)v122
                     && (HIDWORD(v116) == 1 || v20[-SHIDWORD(v116) + 1] == HIBYTE(v122)) )
              {
                break;
              }
              ++v20;
            }
          }
LABEL_197:
          if ( *(v20 - 1) == 13 && (unsigned int)(v116 - 1) <= 1 && v20 < v56 )
          {
            if ( *v20 == 10 )
              v57 = v20 + 1;
            else
              v57 = v20;
            goto LABEL_204;
          }
LABEL_203:
          v57 = v20;
          goto LABEL_204;
        }
        if ( !v105 )
          goto LABEL_203;
        do
        {
          v57 = v20;
          if ( v20 >= v56 )
            break;
          ++v20;
        }
        while ( ((*(unsigned __int8 *)(v105 + ((unsigned __int64)*v57 >> 3)) >> (*v57 & 7)) & 1) == 0 );
LABEL_204:
        if ( (*(_DWORD *)(a1 + 8) | a6) & 0x4000000 | v138 )
        {
          v70 = v107;
        }
        else
        {
          v70 = v107;
          if ( v101
            && (*(_BYTE *)(v101 + 4) & 2) != 0
            && *(_DWORD *)(v101 + 40) > (unsigned int)((_DWORD)v34 - (_DWORD)v57) )
          {
            goto LABEL_269;
          }
          if ( (v99 & 0x40) != 0 && v34 - v57 <= 999 )
          {
            v71 = &v57[v94];
            if ( &v57[v94] > v100 )
            {
              if ( v92 == v103 )
              {
                do
                {
                  v72 = v71;
                  if ( v71 >= v34 )
                    break;
                  ++v71;
                }
                while ( *v72 != v92 );
              }
              else
              {
                do
                {
                  v72 = v71;
                  if ( v71 >= v34 )
                    break;
                  ++v71;
                  v73 = *v72;
                }
                while ( v73 != v92 && v73 != v103 );
              }
              v100 = v72;
              if ( v72 >= v34 )
                goto LABEL_269;
            }
          }
        }
        v136.i64[0] = (__int64)v57;
        v137 = v57;
        v111 = 0;
        v142 = 0;
        v139 = 0;
        v119 = 0;
        v20 = v57;
        v19 = sub_1004AB5CC(v57, v133, v57, 2, &v111, 0, 0);
        v75 = v20;
        v76 = v109;
        if ( v130 != 0 && v109 == 0 )
        {
          v76 = v137;
          v70 = v20;
        }
        v109 = v76;
        if ( (int)v19 > -994 )
        {
          v77 = v108;
          if ( (v19 & 0x80000000) != 0 )
          {
            v34 = (unsigned __int8 *)(a3 + v14);
            if ( (_DWORD)v19 == -993 )
            {
              v120 = v119;
              goto LABEL_244;
            }
            if ( (_DWORD)v19 != -992 )
              goto LABEL_270;
            goto LABEL_237;
          }
          v34 = (unsigned __int8 *)(a3 + v14);
          if ( !(_DWORD)v19 )
            goto LABEL_237;
          if ( (_DWORD)v19 != 1 )
            goto LABEL_270;
LABEL_291:
          if ( (v91 & 1) == 0 )
          {
            if ( 3 * (a8 / 3u) >= 6 )
              memcpy((void *)(a7 + 8), (char *)v113 + 8, 4LL * (unsigned int)(v90 - 2));
            if ( v139 > (int)v90 )
              v140 |= 0x10000u;
            pcre_free(v113);
          }
          v82 = v139 < (int)v90 || (v140 & 0x10000) == 0;
          v83 = v139 / 2;
          if ( v82 )
            v19 = (unsigned int)v83;
          else
            v19 = 0;
          if ( a7 )
          {
            v84 = *(unsigned __int16 *)(a1 + 30);
            if ( v83 <= v84 )
            {
              v85 = 2 * v84 + 2;
              if ( v85 >= a8 )
                v85 = a8;
              if ( v139 < v85 )
              {
                v86 = (_DWORD *)(a7 + 4LL * v139);
                v87 = a7 + (unsigned int)(4 * v85);
                if ( (unsigned __int64)(v86 + 1) > v87 )
                  v87 = (unsigned __int64)(v86 + 1);
                memset(v86, 255, ((v87 + ~a7 - 4LL * v139) & 0xFFFFFFFFFFFFFFFCLL) + 4);
              }
            }
          }
          if ( a8 >= 2 )
          {
            v88 = (const double *)&v134;
            v89 = (int64x2_t)vld1q_dup_f64(v88);
            *(int32x2_t *)a7 = vmovn_s64(vsubq_s64(v136, v89));
          }
          else
          {
            v19 = 0;
          }
          if ( !a2 || (*(_BYTE *)a2 & 0x20) == 0 )
            return v19;
          v81 = v145;
LABEL_317:
          *(_QWORD *)a2[6] = v81;
          return v19;
        }
        v77 = v108;
        if ( (int)v19 > -995 )
        {
          v20 = (unsigned __int8 *)v136.i64[0];
          v34 = (unsigned __int8 *)(a3 + v14);
          if ( v136.i64[0] > (unsigned __int64)v75 )
            goto LABEL_244;
          goto LABEL_237;
        }
        v34 = (unsigned __int8 *)(a3 + v14);
        if ( (_DWORD)v19 != -995 )
        {
          if ( (_DWORD)v19 != -999 )
          {
            if ( (_DWORD)v19 != -996 )
              goto LABEL_270;
            goto LABEL_269;
          }
          goto LABEL_291;
        }
LABEL_237:
        v120 = 0;
        v20 = v75 + 1;
        if ( v106 && v20 < v34 )
        {
          v78 = a3 + v14 - 1 - (_QWORD)v75;
          while ( (*v20 & 0xC0) == 0x80 )
          {
            ++v20;
            if ( !--v78 )
            {
              v20 = v34;
              break;
            }
          }
        }
LABEL_244:
        if ( (v77 & 0x40000) != 0 )
        {
          if ( (_DWORD)v116 )
          {
            if ( (unsigned __int64)v75 < v135 )
            {
              v79 = _pcre_is_newline(v75);
              v34 = (unsigned __int8 *)(a3 + v14);
              if ( v79 )
                goto LABEL_269;
            }
          }
          else if ( (unsigned __int64)v75 <= v135 - SHIDWORD(v116)
                 && *v75 == (unsigned __int8)v122
                 && (HIDWORD(v116) == 1 || v75[1] == HIBYTE(v122)) )
          {
            goto LABEL_269;
          }
        }
        if ( (v102 & 0x10) != 0 || v20 > v34 )
        {
LABEL_269:
          v19 = 0;
LABEL_270:
          if ( (v91 & 1) == 0 )
            pcre_free(v113);
          if ( (_DWORD)v19 && (_DWORD)v19 != -12 )
            return v19;
          if ( v70 )
          {
            if ( a8 >= 2 )
            {
              *(_DWORD *)a7 = (_DWORD)v109 - a3;
              *(_DWORD *)(a7 + 4) = v14;
              if ( a8 != 2 )
                *(_DWORD *)(a7 + 8) = (_DWORD)v70 - a3;
            }
            v19 = 4294967284LL;
          }
          else
          {
            v19 = 0xFFFFFFFFLL;
          }
          if ( !a2 || (*(_BYTE *)a2 & 0x20) == 0 )
            return v19;
          v81 = v146;
          goto LABEL_317;
        }
        v33 = v108;
        v107 = v70;
        if ( v20 > v104
          && *(v20 - 1) == 13
          && v20 < v34
          && *v20 == 10
          && (*(_BYTE *)(a1 + 13) & 8) == 0
          && ((unsigned int)(v116 - 1) < 2 || HIDWORD(v116) == 2) )
        {
          ++v20;
        }
        v145 = 0;
      }
      v56 = v20;
      if ( (unsigned __int64)v20 >= v135 )
        goto LABEL_124;
      while ( 1 )
      {
        if ( (_DWORD)v116 )
        {
          v62 = _pcre_is_newline(v56);
          v34 = (unsigned __int8 *)(a3 + v14);
          if ( v62 )
            goto LABEL_124;
        }
        else
        {
          if ( (unsigned __int64)v56 > v58 - SHIDWORD(v116) || *v56 != (unsigned __int8)v122 )
            goto LABEL_161;
          if ( HIDWORD(v116) == 1 || v56[1] == HIBYTE(v122) )
            goto LABEL_124;
        }
        v58 = v135;
LABEL_161:
        if ( (unsigned __int64)++v56 >= v58 )
          goto LABEL_124;
      }
    }
LABEL_79:
    v144 = a2[3];
    if ( (v29 & 8) == 0 )
      goto LABEL_53;
    goto LABEL_52;
  }
  return 4294967293LL;
}
