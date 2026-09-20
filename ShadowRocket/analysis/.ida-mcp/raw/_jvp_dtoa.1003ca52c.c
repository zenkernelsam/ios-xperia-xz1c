// _jvp_dtoa @ 0x1003ca52c
__int64 __fastcall jvp_dtoa(__int64 a1, unsigned int a2, int a3, _DWORD *a4, int *a5, _QWORD *a6, double a7)
{
  __int64 v12; // x8
  int v13; // w9
  const char *v14; // x1
  _QWORD *v15; // x2
  __int64 v16; // x3
  int *v17; // x22
  __int64 v18; // x24
  int v19; // w28
  __int64 v20; // x9
  int v21; // w8
  int v23; // w8
  unsigned int v24; // w9
  double v25; // d0
  _BOOL4 v26; // w10
  unsigned int v27; // w19
  int v28; // w21
  int v29; // w27
  int v30; // w8
  int v31; // w9
  int v32; // w8
  int v33; // w12
  int v34; // w9
  unsigned int v35; // w20
  int v36; // w8
  __int64 v37; // x26
  int v38; // w25
  unsigned int v39; // w8
  int v40; // w8
  int v41; // w9
  __int64 v42; // x0
  _BYTE *v43; // x23
  __int64 v44; // x26
  double v45; // d0
  int v46; // w8
  unsigned int v47; // w10
  int v48; // w9
  double v49; // d1
  int v50; // w10
  double v51; // d1
  double v52; // d2
  double *v53; // x11
  bool v54; // cc
  int v55; // w11
  double v56; // x9
  double v57; // d2
  double v58; // d3
  int v59; // w9
  double v60; // d2
  double v61; // d3
  unsigned int v62; // w10
  double v63; // d3
  double *v64; // x12
  double v65; // d3
  __int64 v66; // x9
  double v67; // d1
  _QWORD *v68; // x20
  unsigned int *v69; // x27
  double v70; // d2
  double v71; // d1
  __int64 v73; // x9
  _BYTE *v74; // x24
  __int64 v75; // x10
  double v76; // d3
  int v77; // w11
  unsigned int v78; // w11
  double *v79; // x12
  __int64 v80; // x10
  double v81; // d1
  int v82; // w12
  int v83; // w12
  _QWORD *v84; // x19
  _DWORD *v85; // x20
  int v86; // w9
  double v87; // d0
  int v88; // w8
  int v89; // w27
  int v90; // w23
  int v91; // w20
  _QWORD *v92; // x0
  int v93; // w8
  double v94; // d1
  int v95; // w10
  double v96; // d1
  double v97; // d1
  int v98; // w8
  bool v99; // zf
  int v100; // w2
  int v101; // w8
  __int64 v102; // x28
  __int64 v103; // x8
  unsigned __int8 *v104; // x11
  __int64 v105; // x10
  char *v106; // x9
  int v107; // w11
  char v108; // w10
  char *v109; // x11
  bool v110; // cc
  char v111; // w24
  int v112; // w0
  int v113; // w9
  int v114; // w20
  int v115; // w22
  __int64 v116; // x11
  int v117; // w12
  __int64 v118; // x8
  int v119; // w9
  __int64 v120; // x8
  unsigned int v121; // w9
  unsigned int v122; // w10
  _QWORD *v123; // x28
  __int64 v124; // x20
  __int64 v125; // x8
  int v126; // w9
  __int64 v127; // x8
  unsigned int v128; // w9
  unsigned int v129; // w10
  __int64 v130; // x8
  __int64 v131; // x21
  __int64 i; // x19
  char v133; // w20
  __int64 v134; // x25
  int v135; // w23
  int v136; // w25
  int v137; // w9
  __int64 v138; // x8
  int v139; // w26
  __int64 v140; // x8
  unsigned int v141; // w9
  unsigned int v142; // w10
  _DWORD *v143; // x0
  int v144; // w21
  int v145; // w9
  __int64 v146; // x8
  __int64 v147; // x8
  unsigned int v148; // w9
  unsigned int v149; // w10
  __int64 v150; // x8
  __int64 v151; // x11
  _BYTE *v152; // x24
  __int64 v154; // x0
  __int64 v155; // x0
  __int64 v156; // x8
  int v157; // w9
  __int64 v158; // x8
  unsigned int v159; // w9
  unsigned int v160; // w10
  __int64 v161; // x0
  __int64 v162; // x8
  int v163; // w9
  __int64 v164; // x8
  unsigned int v165; // w9
  unsigned int v166; // w10
  int v167; // w8
  bool v168; // cc
  char v169; // w8
  __int64 v170; // x8
  int v171; // w9
  __int64 v172; // x8
  _QWORD *v173; // x25
  __int64 v174; // x8
  __int64 v175; // x8
  __int64 v176; // x8
  _BYTE *v177; // [xsp+0h] [xbp-C0h]
  int v178; // [xsp+Ch] [xbp-B4h]
  int v179; // [xsp+10h] [xbp-B0h]
  int v180; // [xsp+14h] [xbp-ACh]
  int v181; // [xsp+18h] [xbp-A8h]
  int v182; // [xsp+18h] [xbp-A8h]
  int v183; // [xsp+1Ch] [xbp-A4h]
  int v184; // [xsp+1Ch] [xbp-A4h]
  _DWORD *v185; // [xsp+20h] [xbp-A0h]
  _QWORD *v186; // [xsp+28h] [xbp-98h]
  __int64 v187; // [xsp+30h] [xbp-90h]
  int v188; // [xsp+3Ch] [xbp-84h]
  int v189; // [xsp+3Ch] [xbp-84h]
  int v190; // [xsp+40h] [xbp-80h]
  int v191; // [xsp+44h] [xbp-7Ch]
  __int64 v192; // [xsp+48h] [xbp-78h]
  int v193; // [xsp+50h] [xbp-70h]
  __int64 v194; // [xsp+58h] [xbp-68h]
  double v195; // [xsp+60h] [xbp-60h] BYREF
  int v196; // [xsp+68h] [xbp-58h] BYREF
  int v197; // [xsp+6Ch] [xbp-54h] BYREF

  v195 = a7;
  v12 = HIDWORD(*(_QWORD *)&a7);
  if ( (*(_QWORD *)&a7 & 0x8000000000000000LL) != 0 )
  {
    LODWORD(v12) = HIDWORD(a7) & 0x7FFFFFFF;
    HIDWORD(v195) = HIDWORD(a7) & 0x7FFFFFFF;
    v13 = 1;
  }
  else
  {
    v13 = 0;
  }
  *a5 = v13;
  if ( (~(_DWORD)v12 & 0x7FF00000) == 0 )
  {
    *a4 = 9999;
    if ( LODWORD(v195) | v12 & 0xFFFFF )
    {
      v14 = "NaN";
      v15 = a6;
      v16 = 3;
    }
    else
    {
      v14 = "Infinity";
      v15 = a6;
      v16 = 8;
    }
    return sub_1003CB664(a1, v14, v15, v16);
  }
  if ( v195 == 0.0 )
  {
    *a4 = 1;
    v14 = "0";
    v15 = a6;
    v16 = 1;
    return sub_1003CB664(a1, v14, v15, v16);
  }
  v17 = (int *)sub_1003C9EEC(a1, &v195, &v196, &v197);
  LODWORD(v18) = HIDWORD(v195);
  v19 = (HIDWORD(v195) >> 20) & 0x7FF;
  if ( v19 )
  {
    v20 = *(_QWORD *)&v195 & 0xFFFFFFFFFFFFFLL | 0x3FF0000000000000LL;
    v21 = v19 - 1023;
    v18 = HIDWORD(*(_QWORD *)&v195);
    v193 = LODWORD(v195);
  }
  else
  {
    v23 = v196 + v197;
    v193 = LODWORD(v195);
    if ( v196 + v197 < -1041 )
      v24 = LODWORD(v195) << (-18 - v23);
    else
      v24 = ((2 * HIDWORD(v195)) << ~(v23 + 18)) | (LODWORD(v195) >> (v23 + 18));
    v20 = COERCE__INT64((double)v24) - 0x1F0000000000000LL;
    v21 = v23 - 1;
  }
  v25 = (*(double *)&v20 + -1.5) * 0.289529655 + 0.176091259 + (double)v21 * 0.301029996;
  v26 = v25 < 0.0;
  if ( v25 == (double)(int)v25 )
    v26 = 0;
  v27 = (int)v25 - v26;
  v185 = a4;
  v186 = a6;
  if ( v27 > 0x16 || (v18 = HIDWORD(*(_QWORD *)&v195), v193 = LODWORD(v195), v195 >= dbl_10060F398[v27]) )
    v28 = (int)v25 - v26;
  else
    v28 = v27 - 1;
  v29 = v197;
  v30 = v197 + ~v21;
  v31 = v30 & ~(v30 >> 31);
  if ( v30 < 0 )
    v32 = -v30;
  else
    v32 = 0;
  if ( v28 < 0 )
    v33 = -v28;
  else
    v33 = 0;
  if ( v28 >= 0 )
    v31 += v28;
  v180 = v31;
  if ( v28 >= 0 )
    v34 = v28;
  else
    v34 = 0;
  v178 = v33;
  v179 = v34;
  if ( v28 < 0 )
    v32 -= v28;
  v183 = v32;
  if ( a2 <= 9 )
    v35 = a2;
  else
    v35 = 0;
  v36 = v35 - 4;
  if ( v35 < 6 )
    v36 = v35;
  v190 = 1;
  v191 = v36;
  v194 = a1;
  if ( v36 <= 2 )
  {
    if ( (unsigned int)v36 < 2 )
    {
      v181 = 0;
      v37 = 0;
      v188 = -1;
      v38 = -1;
      goto LABEL_60;
    }
    v190 = 0;
    goto LABEL_48;
  }
  if ( v36 == 3 )
  {
    v190 = 0;
  }
  else if ( v36 == 4 )
  {
LABEL_48:
    if ( a3 <= 1 )
      v38 = 1;
    else
      v38 = a3;
    v39 = v38;
    v188 = v38;
    a3 = v38;
    goto LABEL_56;
  }
  v38 = v28 + a3 + 1;
  v188 = v28 + a3;
  if ( v38 > 1 )
    v39 = v28 + a3 + 1;
  else
    v39 = 1;
LABEL_56:
  v181 = a3;
  if ( v39 >= 0x1C )
  {
    LODWORD(v37) = 0;
    v40 = v39 - 24;
    v41 = 4;
    do
    {
      v37 = (unsigned int)(v37 + 1);
      v41 *= 2;
    }
    while ( v41 <= v40 );
  }
  else
  {
    v37 = 0;
  }
LABEL_60:
  v42 = sub_1003C9E94(v194, v37);
  *(_DWORD *)v42 = v37;
  v43 = (_BYTE *)(v42 + 4);
  if ( v35 > 5 )
  {
    v44 = v194;
  }
  else
  {
    v44 = v194;
    if ( (unsigned int)v38 <= 0xE )
    {
      v45 = v195;
      v46 = v28 - 1;
      if ( v28 < 1 )
      {
        if ( v28 )
        {
          v50 = -v28;
          v51 = v195 * dbl_10060F398[-v28 & 0xF];
          if ( (unsigned int)-v28 >= 0x10 )
          {
            v78 = (unsigned int)v50 >> 4;
            v48 = 2;
            v79 = dbl_10060F450;
            do
            {
              if ( (v78 & 1) != 0 )
              {
                ++v48;
                v51 = *v79 * v51;
              }
              ++v79;
              v54 = v78 > 1;
              v78 >>= 1;
            }
            while ( v54 );
          }
          else
          {
            v48 = 2;
          }
        }
        else
        {
          v50 = 0;
          v48 = 2;
          v51 = v195;
        }
      }
      else
      {
        if ( (v28 & 0x100) != 0 )
        {
          v47 = (unsigned __int8)v28 >> 4;
          v48 = 3;
          v49 = v195 / 1.0e256;
        }
        else
        {
          v47 = (unsigned int)v28 >> 4;
          v48 = 2;
          v49 = v195;
        }
        v52 = dbl_10060F398[v28 & 0xF];
        if ( v47 )
        {
          v53 = dbl_10060F450;
          do
          {
            if ( (v47 & 1) != 0 )
            {
              ++v48;
              v52 = v52 * *v53;
            }
            ++v53;
            v54 = v47 > 1;
            v47 >>= 1;
          }
          while ( v54 );
        }
        v50 = 0;
        v51 = v49 / v52;
      }
      if ( v27 < 0x17 || (v51 < 1.0 ? (v54 = v38 < 1) : (v54 = 1), v54) )
      {
        v55 = v38;
        v46 = v28;
      }
      else
      {
        if ( v188 < 1 )
        {
LABEL_129:
          v195 = v45;
          v193 = LODWORD(v45);
          v18 = HIDWORD(*(_QWORD *)&v45);
          goto LABEL_130;
        }
        v51 = v51 * 10.0;
        ++v48;
        v55 = v188;
      }
      *(_QWORD *)&v56 = COERCE__INT64((double)v48 * v51 + 7.0) - 0x340000000000000LL;
      v57 = v56;
      if ( v55 )
      {
        v58 = dbl_10060F398[v55 - 1];
        v59 = (int)v51;
        if ( v190 )
        {
          v60 = 0.5 / v58 - v57;
          if ( v28 < 0 && v50 >= 307 )
          {
            v61 = dbl_10060F398[v50 & 0xF];
            v62 = (unsigned int)(v50 - 256) >> 4;
            v63 = v61 * 2.49503151e-68;
            v64 = dbl_10060F450;
            do
            {
              if ( (v62 & 1) != 0 )
                v63 = v63 * *v64;
              ++v64;
              v54 = v62 > 1;
              v62 >>= 1;
            }
            while ( v54 );
            if ( v60 < v63 )
              v60 = v63;
          }
          v65 = v51 - (double)v59;
          *v43 = v59 + 48;
          if ( 1.0 - v65 < v60 )
          {
            v66 = 5;
LABEL_124:
            v85 = v185;
            v84 = v186;
            goto LABEL_172;
          }
          if ( v55 <= 1 )
            v73 = 1;
          else
            v73 = (unsigned int)v55;
          v74 = (_BYTE *)(v42 + 5);
          v75 = v73 - 1;
          v66 = 5;
          while ( 1 )
          {
            if ( v65 < v60 )
            {
              v28 = v46;
              goto LABEL_339;
            }
            if ( !v75 )
              break;
            v60 = v60 * 10.0;
            v76 = v65 * 10.0;
            v77 = (int)v76;
            v65 = v76 - (double)(int)v76;
            ++v66;
            *v74++ = v77 + 48;
            --v75;
            if ( 1.0 - v65 < v60 )
              goto LABEL_124;
          }
        }
        else
        {
          v70 = v58 * v57;
          v71 = v51 - (double)v59;
          *v43 = v59 + 48;
          if ( v71 == 0.0 || v55 == 1 )
          {
            v66 = 5;
          }
          else
          {
            v80 = 5;
            do
            {
              v81 = v71 * 10.0;
              v82 = (int)v81;
              v71 = v81 - (double)(int)v81;
              if ( v71 == 0.0 )
                v55 = v80 - 3;
              v66 = v80 + 1;
              *(_BYTE *)(v42 + v80) = v82 + 48;
              v83 = v80++ - 3;
            }
            while ( v83 != v55 );
          }
          if ( v71 > v70 + 0.5 )
            goto LABEL_124;
          if ( v71 < 0.5 - v70 )
          {
            v74 = (_BYTE *)(v66 + v42 + 1);
            v85 = v185;
            v84 = v186;
            do
            {
              v86 = (unsigned __int8)*(v74 - 2);
              --v74;
            }
            while ( v86 == 48 );
            goto LABEL_178;
          }
        }
      }
      else
      {
        v67 = v51 + -5.0;
        if ( v67 > v56 )
        {
          v68 = 0;
          v69 = 0;
          v28 = v46;
          goto LABEL_298;
        }
        if ( v67 < -v56 )
        {
LABEL_155:
          v68 = 0;
          v69 = 0;
          goto LABEL_318;
        }
      }
      goto LABEL_129;
    }
  }
LABEL_130:
  if ( v28 <= 14 && (v196 & 0x80000000) == 0 )
  {
    v87 = dbl_10060F398[v28];
    if ( (v181 & 0x80000000) == 0 || v38 >= 1 )
    {
      v93 = (int)(v195 / v87);
      v94 = v195 - (double)v93 * v87;
      *v43 = v93 + 48;
      v85 = v185;
      v84 = v186;
      v66 = 5;
      if ( v94 != 0.0 )
      {
        v95 = v38 - 1;
        if ( v38 == 1 )
        {
LABEL_146:
          v97 = v94 + v94;
          if ( v97 > v87 || ((v98 = v93 & 1, v97 == v87) ? (v99 = v98 == 0) : (v99 = 1), !v99) )
          {
            v46 = v28;
LABEL_172:
            v104 = (unsigned __int8 *)(v66 + v42 - 1);
            v105 = v66 - 4;
            while ( 1 )
            {
              v106 = (char *)v104;
              v107 = *v104;
              if ( v107 != 57 )
                break;
              v104 = (unsigned __int8 *)(v106 - 1);
              if ( !--v105 )
              {
                ++v46;
                *v43 = 48;
                v108 = 49;
                v109 = (char *)(v42 + 4);
                goto LABEL_177;
              }
            }
            v108 = v107 + 1;
            v109 = v106;
LABEL_177:
            v74 = v106 + 1;
            *v109 = v108;
LABEL_178:
            v28 = v46;
            if ( !v17 )
              goto LABEL_349;
            goto LABEL_346;
          }
        }
        else
        {
          while ( 1 )
          {
            v96 = v94 * 10.0;
            v93 = (int)(v96 / v87);
            v94 = v96 - (double)v93 * v87;
            *(_BYTE *)(v42 + v66++) = v93 + 48;
            if ( v94 == 0.0 )
              break;
            if ( !--v95 )
              goto LABEL_146;
          }
        }
      }
      v74 = (_BYTE *)(v42 + v66);
      if ( !v17 )
        goto LABEL_349;
      goto LABEL_346;
    }
    if ( (v38 & 0x80000000) == 0 )
    {
      v68 = 0;
      v69 = 0;
      if ( v195 <= v87 * 5.0 )
        goto LABEL_318;
LABEL_298:
      v123 = 0;
      v74 = (_BYTE *)(v42 + 5);
      *(_BYTE *)(v42 + 4) = 49;
      ++v28;
      goto LABEL_330;
    }
    goto LABEL_155;
  }
  v177 = (_BYTE *)(v42 + 4);
  v187 = v42;
  if ( v190 )
  {
    v88 = v196 + 1075;
    if ( v19 )
      v88 = 54 - v29;
    v89 = v183;
    v90 = v88 + v183;
    v91 = v88 + v180;
    v92 = *(_QWORD **)(v44 + 8);
    if ( v92 )
    {
      *(_QWORD *)(v44 + 8) = *v92;
    }
    else
    {
      v92 = jv_mem_alloc(0x24u);
      v92[1] = 0x200000001LL;
    }
    v100 = v178;
    *((_DWORD *)v92 + 6) = 1;
    v192 = (__int64)v92;
    v92[2] = &_mh_execute_header;
  }
  else
  {
    v192 = 0;
    v89 = v183;
    v90 = v183;
    v91 = v180;
    v100 = v178;
  }
  if ( v89 >= 1 && v91 >= 1 )
  {
    if ( v89 >= (unsigned int)v91 )
      v101 = v91;
    else
      v101 = v89;
    v90 -= v101;
    v89 -= v101;
    v91 -= v101;
  }
  v184 = v89;
  if ( v100 < 1 )
  {
    v102 = (__int64)v17;
  }
  else if ( v190 )
  {
    v192 = sub_1003CA030(v44, v192);
    v102 = sub_1003CA160(v44);
    if ( v17 )
    {
      v103 = v17[2];
      if ( (int)v103 < 8 )
      {
        *(_QWORD *)v17 = *(_QWORD *)(v44 + 8 * v103);
        *(_QWORD *)(v44 + 8 * v103) = v17;
      }
      else
      {
        jv_mem_free(v17);
      }
    }
  }
  else
  {
    v102 = sub_1003CA030(v44, v17);
  }
  v69 = *(unsigned int **)(v44 + 8);
  if ( v69 )
  {
    *(_QWORD *)(v44 + 8) = *(_QWORD *)v69;
  }
  else
  {
    v69 = (unsigned int *)jv_mem_alloc(0x24u);
    *((_QWORD *)v69 + 1) = 0x200000001LL;
  }
  v69[6] = 1;
  *((_QWORD *)v69 + 2) = &_mh_execute_header;
  if ( v179 >= 1 )
    v69 = (unsigned int *)sub_1003CA030(v44, v69);
  if ( v190 )
    v110 = 1;
  else
    v110 = v191 <= 1;
  if ( !v110 || v193 || (v18 & 0xFFFFF) != 0 || (v18 & 0x7FE00000) == 0 )
  {
    v111 = 1;
  }
  else
  {
    v111 = 0;
    ++v90;
    ++v91;
  }
  v112 = sub_1003CBC74(v69[v69[5] + 5]);
  v113 = v91;
  v114 = (v112 - (v91 & ~(v91 >> 31)) + 28) & 0x1F;
  v115 = v114 + v113;
  if ( v114 + v90 >= 1 )
    v102 = sub_1003CA290(v44, v102);
  v43 = v177;
  if ( v115 >= 1 )
    v69 = (unsigned int *)sub_1003CA290(v44, v69);
  v116 = v187;
  v117 = v191;
  if ( v27 < 0x17 )
    goto LABEL_211;
  v118 = *(int *)(v102 + 20);
  v119 = v69[5];
  if ( (_DWORD)v118 == v119 )
  {
    v120 = 4 * v118 + 20;
    while ( 1 )
    {
      v121 = *(_DWORD *)(v102 + v120);
      v122 = *(unsigned int *)((char *)v69 + v120);
      if ( v121 != v122 )
        break;
      v120 -= 4;
      if ( v120 + 8 <= 28 )
        goto LABEL_211;
    }
    if ( v121 >= v122 )
      goto LABEL_211;
LABEL_207:
    --v28;
    v17 = (int *)sub_1003CB6F0(v44, v102, 10, 0);
    if ( v190 )
      v192 = sub_1003CB6F0(v44, v192, 10, 0);
    v116 = v187;
    v117 = v191;
    v38 = v188;
    goto LABEL_212;
  }
  if ( (int)v118 < v119 )
    goto LABEL_207;
LABEL_211:
  v17 = (int *)v102;
LABEL_212:
  if ( v38 <= 0 && (v117 == 5 || v117 == 3) )
  {
    if ( v38 < 0 )
    {
      v68 = (_QWORD *)v192;
    }
    else
    {
      v69 = (unsigned int *)sub_1003CB6F0(v44, v69, 5, 0);
      v125 = v17[5];
      v126 = v69[5];
      v68 = (_QWORD *)v192;
      if ( (_DWORD)v125 == v126 )
      {
        v127 = 4 * v125 + 20;
        v42 = v187;
        while ( 1 )
        {
          v128 = *(int *)((char *)v17 + v127);
          v129 = *(unsigned int *)((char *)v69 + v127);
          if ( v128 != v129 )
            break;
          v127 -= 4;
          if ( v127 + 8 <= 28 )
            goto LABEL_318;
        }
        if ( v128 < v129 )
          goto LABEL_318;
        goto LABEL_298;
      }
      v42 = v187;
      if ( (int)v125 > v126 )
        goto LABEL_298;
    }
LABEL_318:
    v123 = 0;
    v28 = ~v181;
    v74 = v43;
    goto LABEL_330;
  }
  v182 = v28;
  if ( !v190 )
  {
    if ( v38 <= 1 )
      v130 = 1;
    else
      v130 = (unsigned int)v38;
    v131 = v130 - 1;
    v74 = (_BYTE *)(v116 + 5);
    for ( i = 5; ; ++i )
    {
      v133 = sub_1003CB7D4(v17, v69) + 48;
      *(v74 - 1) = v133;
      if ( !v17[6] && v17[5] < 2 )
      {
        v123 = 0;
        v28 = v182;
        goto LABEL_329;
      }
      if ( !v131 )
        break;
      v17 = (int *)sub_1003CB6F0(v44, v17, 10, 0);
      --v131;
      ++v74;
    }
    v123 = 0;
    v28 = v182;
LABEL_288:
    v161 = sub_1003CA290(v44, v17);
    v17 = (int *)v161;
    v162 = *(int *)(v161 + 20);
    v163 = v69[5];
    if ( (_DWORD)v162 == v163 )
    {
      v164 = 4 * v162 + 20;
      v151 = v187;
      while ( 1 )
      {
        v165 = *(_DWORD *)(v161 + v164);
        v166 = *(unsigned int *)((char *)v69 + v164);
        if ( v165 != v166 )
          break;
        v164 -= 4;
        if ( v164 + 8 <= 28 )
        {
          if ( (v133 & 1) != 0 )
            goto LABEL_295;
          goto LABEL_301;
        }
      }
      if ( v165 >= v166 )
        goto LABEL_295;
    }
    else
    {
      v151 = v187;
      if ( (int)v162 > v163 )
      {
LABEL_295:
        v68 = (_QWORD *)v192;
LABEL_322:
        v74 = (_BYTE *)(v151 + i);
        v170 = i - 4;
        while ( 1 )
        {
          v171 = (unsigned __int8)*(v74 - 1);
          if ( v171 != 57 )
            break;
          --v74;
          if ( !--v170 )
          {
            v74 = (_BYTE *)(v151 + 5);
            ++v28;
            *(_BYTE *)(v151 + 4) = 49;
            goto LABEL_330;
          }
        }
        *(v74 - 1) = v171 + 1;
        goto LABEL_330;
      }
    }
LABEL_301:
    v74 = (_BYTE *)(i + v151 + 1);
    do
    {
      v167 = (unsigned __int8)*(v74 - 2);
      --v74;
    }
    while ( v167 == 48 );
    goto LABEL_329;
  }
  if ( v114 + v184 < 1 )
  {
    v124 = v192;
    v123 = (_QWORD *)v192;
  }
  else
  {
    v123 = (_QWORD *)sub_1003CA290(v44, v192);
    v124 = (__int64)v123;
  }
  v189 = v38;
  if ( (v111 & 1) == 0 )
  {
    v134 = sub_1003C9E94(v44, *((unsigned int *)v123 + 2));
    memcpy((void *)(v134 + 16), v123 + 2, 4LL * *((int *)v123 + 5) + 8);
    v124 = sub_1003CA290(v44, v134);
  }
  v135 = 1;
  i = 4;
  while ( 1 )
  {
    v136 = sub_1003CB7D4(v17, v69);
    v137 = v17[5];
    v138 = *((int *)v123 + 5);
    v139 = v137 - v138;
    if ( v137 == (_DWORD)v138 )
    {
      v140 = 4 * v138 + 20;
      while ( 1 )
      {
        v141 = *(int *)((char *)v17 + v140);
        v142 = *(_DWORD *)((char *)v123 + v140);
        if ( v141 != v142 )
          break;
        v140 -= 4;
        if ( v140 + 8 <= 28 )
        {
          v139 = 0;
          goto LABEL_245;
        }
      }
      if ( v141 < v142 )
        v139 = -1;
      else
        v139 = 1;
    }
LABEL_245:
    v143 = (_DWORD *)sub_1003CA3B0(v194, v69, v124);
    if ( v143[4] )
    {
      v144 = 1;
LABEL_256:
      v150 = (int)v143[2];
      if ( (int)v150 < 8 )
      {
        *(_QWORD *)v143 = *(_QWORD *)(v194 + 8 * v150);
        *(_QWORD *)(v194 + 8 * v150) = v143;
      }
      else
      {
        jv_mem_free(v143);
      }
      goto LABEL_259;
    }
    v145 = v17[5];
    v146 = (int)v143[5];
    v144 = v145 - v146;
    if ( v145 != (_DWORD)v146 )
      goto LABEL_256;
    v147 = 4 * v146 + 20;
    while ( 1 )
    {
      v148 = *(int *)((char *)v17 + v147);
      v149 = *(_DWORD *)((char *)v143 + v147);
      if ( v148 != v149 )
        break;
      v147 -= 4;
      if ( v147 + 8 <= 28 )
      {
        v144 = 0;
        goto LABEL_255;
      }
    }
    v144 = v148 < v149 ? -1 : 1;
LABEL_255:
    if ( v143 )
      goto LABEL_256;
LABEL_259:
    v192 = v124;
    v151 = v187;
    v152 = (_BYTE *)(v187 + i);
    v133 = v136 + 48;
    if ( v191 != 1 && !v144 && (v193 & 1) == 0 )
    {
      if ( v136 == 9 )
      {
        v44 = v194;
        v28 = v182;
        goto LABEL_286;
      }
      v169 = v136 + 49;
      if ( v139 <= 0 )
        v169 = v136 + 48;
      *v152 = v169;
      v74 = v152 + 1;
      v44 = v194;
      v28 = v182;
LABEL_316:
      v43 = v177;
      goto LABEL_329;
    }
    if ( v139 < 0 || v191 != 1 && !v139 && (v193 & 1) == 0 )
      break;
    if ( v144 >= 1 )
    {
      v44 = v194;
      v28 = v182;
      if ( v136 != 9 )
      {
        *v152 = v136 + 49;
        v74 = v152 + 1;
        goto LABEL_316;
      }
LABEL_286:
      v43 = v177;
      goto LABEL_321;
    }
    ++i;
    *v152 = v133;
    v44 = v194;
    v28 = v182;
    if ( v135 == v189 )
    {
      v43 = v177;
      goto LABEL_288;
    }
    v17 = (int *)sub_1003CB6F0(v194, v17, 10, 0);
    if ( v123 == (_QWORD *)v192 )
    {
      v154 = sub_1003CB6F0(v194, v192, 10, 0);
      v123 = (_QWORD *)v154;
    }
    else
    {
      v123 = (_QWORD *)sub_1003CB6F0(v194, v123, 10, 0);
      v154 = sub_1003CB6F0(v194, v192, 10, 0);
    }
    v124 = v154;
    ++v135;
  }
  if ( !v17[6] )
  {
    v168 = v144 < 1 || v17[5] <= 1;
    v44 = v194;
    v43 = v177;
    if ( v168 )
      goto LABEL_309;
LABEL_276:
    v155 = sub_1003CA290(v44, v17);
    v17 = (int *)v155;
    v156 = *(int *)(v155 + 20);
    v157 = v69[5];
    if ( (_DWORD)v156 == v157 )
    {
      v158 = 4 * v156 + 20;
      v28 = v182;
      v151 = v187;
      while ( 1 )
      {
        v159 = *(_DWORD *)(v155 + v158);
        v160 = *(unsigned int *)((char *)v69 + v158);
        if ( v159 != v160 )
          break;
        v158 -= 4;
        if ( v158 + 8 <= 28 )
        {
          if ( (v136 & 1) != 0 )
            goto LABEL_320;
          goto LABEL_328;
        }
      }
      if ( v159 < v160 )
        goto LABEL_328;
    }
    else
    {
      v28 = v182;
      v151 = v187;
      if ( (int)v156 <= v157 )
        goto LABEL_328;
    }
LABEL_320:
    if ( v136 != 9 )
    {
      v133 = v136 + 49;
      goto LABEL_328;
    }
LABEL_321:
    v68 = (_QWORD *)v192;
    ++i;
    *v152 = 57;
    goto LABEL_322;
  }
  v44 = v194;
  v43 = v177;
  if ( v144 >= 1 )
    goto LABEL_276;
LABEL_309:
  v28 = v182;
LABEL_328:
  *v152 = v133;
  v74 = v152 + 1;
LABEL_329:
  v68 = (_QWORD *)v192;
LABEL_330:
  if ( !v69 )
  {
LABEL_333:
    if ( !v68 )
      goto LABEL_339;
    goto LABEL_334;
  }
  v172 = (int)v69[2];
  if ( (int)v172 >= 8 )
  {
    jv_mem_free(v69);
    goto LABEL_333;
  }
  *(_QWORD *)v69 = *(_QWORD *)(v44 + 8 * v172);
  *(_QWORD *)(v44 + 8 * v172) = v69;
  if ( v68 )
  {
LABEL_334:
    v173 = v68;
    v85 = v185;
    v84 = v186;
    if ( v123 && v123 != v173 )
    {
      v174 = *((int *)v123 + 2);
      if ( (int)v174 < 8 )
      {
        *v123 = *(_QWORD *)(v44 + 8 * v174);
        *(_QWORD *)(v44 + 8 * v174) = v123;
      }
      else
      {
        jv_mem_free(v123);
      }
    }
    v175 = *((int *)v173 + 2);
    if ( (int)v175 < 8 )
    {
      *v173 = *(_QWORD *)(v44 + 8 * v175);
      *(_QWORD *)(v44 + 8 * v175) = v173;
      if ( !v17 )
        goto LABEL_349;
      goto LABEL_346;
    }
    jv_mem_free(v173);
    if ( v17 )
      goto LABEL_346;
    goto LABEL_349;
  }
LABEL_339:
  v85 = v185;
  v84 = v186;
  if ( !v17 )
    goto LABEL_349;
LABEL_346:
  v176 = v17[2];
  if ( (int)v176 < 8 )
  {
    *(_QWORD *)v17 = *(_QWORD *)(v44 + 8 * v176);
    *(_QWORD *)(v44 + 8 * v176) = v17;
  }
  else
  {
    jv_mem_free(v17);
  }
LABEL_349:
  *v74 = 0;
  *v85 = v28 + 1;
  if ( v84 )
    *v84 = v74;
  return (__int64)v43;
}
