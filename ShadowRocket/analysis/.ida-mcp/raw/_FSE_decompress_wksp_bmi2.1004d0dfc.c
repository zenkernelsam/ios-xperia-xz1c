// _FSE_decompress_wksp_bmi2 @ 0x1004d0dfc
__int64 __fastcall FSE_decompress_wksp_bmi2(
        _BYTE *a1,
        __int64 a2,
        _DWORD *a3,
        size_t a4,
        unsigned int a5,
        unsigned __int16 *a6,
        unsigned __int64 a7)
{
  unsigned __int64 v7; // x20
  unsigned __int16 *v16; // x21
  unsigned __int64 v17; // x0
  unsigned __int8 *v18; // x1
  int v19; // w8
  _BYTE *v20; // x24
  unsigned __int64 v21; // x25
  unsigned __int64 v22; // x9
  unsigned int v23; // w15
  unsigned __int64 *v24; // x10
  unsigned __int64 v25; // x8
  unsigned __int64 *v26; // x11
  unsigned __int64 v27; // x12
  unsigned __int64 v28; // x14
  __int64 v29; // x12
  __int64 v30; // x16
  __int64 v31; // x13
  __int64 v32; // x17
  _BYTE *v33; // x0
  unsigned __int64 v34; // x8
  unsigned int v35; // w13
  __int64 *v36; // x9
  unsigned __int64 v37; // x8
  __int64 *v38; // x10
  unsigned __int64 v39; // x11
  __int64 v40; // x14
  __int64 v41; // x11
  __int64 v42; // x15
  __int64 v43; // x12
  __int64 v44; // x16
  _BYTE *v45; // x0
  unsigned __int64 *v46; // x12
  __int64 *v47; // x11
  __int64 v48; // x14
  bool v49; // w2
  unsigned __int16 *v50; // x16
  __int64 v51; // x2
  char v52; // w3
  __int64 v53; // x16
  int v54; // w15
  unsigned __int64 v55; // x16
  unsigned __int16 *v56; // x17
  __int64 v57; // x3
  char v58; // w4
  __int64 v59; // x17
  int v60; // w15
  unsigned __int64 v61; // x17
  unsigned __int16 *v62; // x16
  __int64 v63; // x2
  char v64; // w4
  __int64 v65; // x16
  int v66; // w15
  unsigned __int16 *v67; // x17
  __int64 v68; // x2
  __int64 v69; // x17
  unsigned __int64 v70; // x2
  _BYTE *v71; // x1
  _BYTE *i; // x0
  unsigned __int16 *v73; // x3
  __int64 v74; // x16
  char v75; // w5
  __int64 v76; // x3
  unsigned int v77; // w4
  __int64 v78; // x15
  __int64 v79; // x3
  int v80; // w5
  unsigned __int64 v81; // x3
  unsigned __int16 *v82; // x14
  __int64 v83; // x17
  char v84; // w15
  __int64 v85; // x14
  unsigned int v86; // w5
  __int64 v87; // x4
  __int64 v88; // x14
  _BYTE *v89; // x3
  __int64 v90; // x14
  bool v91; // w1
  unsigned __int16 *v92; // x15
  __int64 v93; // x1
  char v94; // w2
  unsigned __int64 v95; // x3
  unsigned int v96; // w13
  unsigned __int16 *v97; // x15
  __int64 v98; // x16
  char v99; // w2
  unsigned __int64 v100; // x4
  unsigned int v101; // w13
  unsigned __int16 *v102; // x15
  __int64 v103; // x1
  char v104; // w2
  unsigned __int64 v105; // x3
  unsigned int v106; // w13
  unsigned __int16 *v107; // x16
  __int64 v108; // x1
  char v109; // w2
  unsigned __int64 v110; // x3
  unsigned __int64 v111; // x1
  _BYTE *v112; // x17
  _BYTE *j; // x0
  unsigned __int16 *v114; // x2
  __int64 v115; // x15
  char v116; // w3
  int v117; // w4
  unsigned int v118; // w2
  __int64 v119; // x3
  __int64 v120; // x3
  unsigned __int16 *v121; // x13
  __int64 v122; // x16
  char v123; // w14
  int v124; // w4
  __int64 v125; // x14
  _BYTE *v126; // x2
  _BYTE *v127; // x8
  __int64 v128; // x9
  _BYTE *v129; // x8
  __int64 v130; // x9
  int v131; // [xsp+0h] [xbp-90h] BYREF
  unsigned int v132; // [xsp+4h] [xbp-8Ch] BYREF
  __int64 v133; // [xsp+8h] [xbp-88h] BYREF
  __int64 v134; // [xsp+10h] [xbp-80h]
  __int64 v135; // [xsp+18h] [xbp-78h] BYREF
  __int64 v136; // [xsp+20h] [xbp-70h]
  unsigned __int64 v137; // [xsp+28h] [xbp-68h] BYREF
  unsigned int v138; // [xsp+30h] [xbp-60h]
  unsigned __int64 v139; // [xsp+38h] [xbp-58h]
  unsigned __int8 *v140; // [xsp+40h] [xbp-50h]
  unsigned __int8 *v141; // [xsp+48h] [xbp-48h]

  v131 = 255;
  if ( a7 < 0x200 )
    return -1;
  v7 = FSE_readNCount_bmi2(a6, &v131, &v132, a3, a4);
  if ( v7 > 0xFFFFFFFFFFFFFF88LL )
    return v7;
  if ( v132 > a5
    || (((1LL << v132) + 4LL * (1 << v132) + 2LL * (unsigned int)(v131 + 1) + 19) & 0xFFFFFFFFFFFFFFFCLL) + 516 > a7 )
  {
    return -44;
  }
  v16 = a6 + 256;
  v17 = sub_1004D0B90(a6 + 256, a6);
  if ( v17 > 0xFFFFFFFFFFFFFF88LL )
    return v17;
  v18 = (unsigned __int8 *)a3 + v7;
  v7 = a4 - v7;
  v19 = a6[257];
  v20 = &a1[a2];
  v21 = (unsigned __int64)&a1[a2 - 3];
  if ( !v19 )
  {
    v7 = sub_1004D1670(&v137, v18, v7);
    if ( v7 > 0xFFFFFFFFFFFFFF88LL )
      return v7;
    sub_1004D1790(&v135, &v137, v16);
    sub_1004D1790(&v133, &v137, v16);
    v23 = v138;
    if ( v138 > 0x40 )
      return -20;
    v24 = (unsigned __int64 *)v139;
    v25 = (unsigned __int64)v141;
    if ( v139 >= (unsigned __int64)v141 )
    {
      v24 = (unsigned __int64 *)(v139 - ((unsigned __int64)v138 >> 3));
      v23 = v138 & 7;
      v26 = (unsigned __int64 *)v140;
      v46 = v24;
    }
    else
    {
      v26 = (unsigned __int64 *)v140;
      if ( (unsigned __int8 *)v139 != v140 )
      {
        v27 = (unsigned __int64)v138 >> 3;
        if ( v139 - v27 >= (unsigned __int64)v140 )
          v27 = (unsigned int)v27;
        else
          v27 = (unsigned int)(v139 - (_DWORD)v140);
        v24 = (unsigned __int64 *)(v139 - v27);
        v23 = v138 - 8 * v27;
        v28 = *(_QWORD *)(v139 - v27);
        v30 = v135;
        v29 = v136;
        v32 = v133;
        v31 = v134;
        if ( v23 > 0x40 )
        {
          v24 = (unsigned __int64 *)&unk_100673DA8;
          v33 = a1;
LABEL_65:
          v70 = (unsigned __int64)(v20 - 2);
          if ( v33 > v20 - 2 )
            return -70;
          v71 = (_BYTE *)(v33 - a1);
          for ( i = v33 + 1; ; i += 2 )
          {
            v73 = (unsigned __int16 *)(v29 + 4 * v30);
            v74 = *v73;
            v75 = *((_BYTE *)v73 + 2);
            v76 = *((unsigned __int8 *)v73 + 3);
            v77 = v23 + v76;
            v78 = dword_100673D28[v76];
            *(i - 1) = v75;
            if ( v77 > 0x40 )
            {
              v127 = (_BYTE *)(v31 + 4 * v32 + 2);
              v128 = 2;
LABEL_127:
              *i = *v127;
              return (__int64)&v71[v128];
            }
            if ( (unsigned __int64)v24 >= v25 )
              break;
            if ( v24 != v26 )
            {
              v79 = v77 >> 3;
              if ( (unsigned __int64 *)((char *)v24 - v79) < v26 )
                LODWORD(v79) = (_DWORD)v24 - (_DWORD)v26;
              v80 = v77 - 8 * v79;
              goto LABEL_74;
            }
            v80 = v77;
            v81 = v28;
LABEL_75:
            if ( (unsigned __int64)i > v70 )
              return -70;
            v30 = ((v28 >> -(char)v77) & v78) + v74;
            v82 = (unsigned __int16 *)(v31 + 4 * v32);
            v83 = *v82;
            v84 = *((_BYTE *)v82 + 2);
            v85 = *((unsigned __int8 *)v82 + 3);
            v86 = v80 + v85;
            v87 = dword_100673D28[v85];
            *i = v84;
            if ( v86 > 0x40 )
            {
              v127 = (_BYTE *)(v29 + 4 * v30 + 2);
              ++i;
              v128 = 3;
              goto LABEL_127;
            }
            if ( (unsigned __int64)v24 >= v25 )
            {
              LODWORD(v88) = v86 >> 3;
              v23 = v86 & 7;
            }
            else
            {
              if ( v24 == v26 )
              {
                v23 = v86;
                v28 = v81;
                goto LABEL_84;
              }
              v88 = v86 >> 3;
              if ( (unsigned __int64 *)((char *)v24 - v88) < v26 )
                LODWORD(v88) = (_DWORD)v24 - (_DWORD)v26;
              v23 = v86 - 8 * v88;
            }
            v24 = (unsigned __int64 *)((char *)v24 - (unsigned int)v88);
            v28 = *v24;
LABEL_84:
            v32 = ((v81 >> -(char)v86) & v87) + v83;
            v71 += 2;
            v89 = i + 1;
            if ( (unsigned __int64)v89 > v70 )
              return -70;
          }
          LODWORD(v79) = v77 >> 3;
          v80 = v77 & 7;
LABEL_74:
          v24 = (unsigned __int64 *)((char *)v24 - (unsigned int)v79);
          v81 = *v24;
          goto LABEL_75;
        }
LABEL_54:
        v33 = a1;
        do
        {
          if ( (unsigned __int64)v24 >= v25 )
          {
            LODWORD(v48) = v23 >> 3;
            v23 &= 7u;
            v49 = 1;
          }
          else
          {
            if ( v24 == v26 )
              goto LABEL_65;
            v48 = v23 >> 3;
            v49 = (unsigned __int64 *)((char *)v24 - v48) >= v26;
            if ( (unsigned __int64 *)((char *)v24 - v48) < v26 )
              LODWORD(v48) = (_DWORD)v24 - (_DWORD)v26;
            v23 -= 8 * v48;
          }
          v24 = (unsigned __int64 *)((char *)v24 - (unsigned int)v48);
          v28 = *v24;
          if ( (unsigned __int64)v33 >= v21 || !v49 )
            goto LABEL_65;
          v50 = (unsigned __int16 *)(v29 + 4 * v30);
          v51 = *v50;
          v52 = *((_BYTE *)v50 + 2);
          v53 = *((unsigned __int8 *)v50 + 3);
          v54 = v23 + v53;
          v55 = (v28 >> -(char)v54) & dword_100673D28[v53];
          *v33 = v52;
          v56 = (unsigned __int16 *)(v31 + 4 * v32);
          v57 = *v56;
          v58 = *((_BYTE *)v56 + 2);
          v59 = *((unsigned __int8 *)v56 + 3);
          v60 = v54 + v59;
          v61 = (v28 >> -(char)v60) & dword_100673D28[v59];
          v33[1] = v58;
          v62 = (unsigned __int16 *)(v29 + 4 * v55 + 4 * v51);
          v63 = *v62;
          v64 = *((_BYTE *)v62 + 2);
          v65 = *((unsigned __int8 *)v62 + 3);
          v66 = v60 + v65;
          v30 = ((v28 >> -(char)v66) & dword_100673D28[v65]) + v63;
          v33[2] = v64;
          v67 = (unsigned __int16 *)(v31 + 4 * v61 + 4 * v57);
          v68 = *v67;
          LOBYTE(v57) = *((_BYTE *)v67 + 2);
          v69 = *((unsigned __int8 *)v67 + 3);
          v23 = v66 + v69;
          v32 = ((v28 >> -(char)v23) & dword_100673D28[v69]) + v68;
          v33[3] = v57;
          v33 += 4;
        }
        while ( v23 <= 0x40 );
        v24 = (unsigned __int64 *)&unk_100673DA8;
        goto LABEL_65;
      }
      v46 = &v137;
      v26 = (unsigned __int64 *)v139;
    }
    v28 = *v46;
    v30 = v135;
    v29 = v136;
    v32 = v133;
    v31 = v134;
    goto LABEL_54;
  }
  if ( !v7 )
    return -72;
  v140 = v18;
  v141 = v18 + 8;
  if ( v7 < 8 )
  {
    v34 = *v18;
    v139 = (unsigned __int64)v18;
    v137 = v34;
    if ( (__int64)v7 > 4 )
    {
      if ( v7 != 5 )
      {
        if ( v7 != 6 )
          v34 |= (unsigned __int64)v18[6] << 48;
        v34 += (unsigned __int64)v18[5] << 40;
      }
      v34 += (unsigned __int64)v18[4] << 32;
    }
    else
    {
      if ( v7 == 2 )
      {
LABEL_38:
        v137 = v34 + ((unsigned __int64)v18[1] << 8);
        goto LABEL_39;
      }
      if ( v7 == 3 )
      {
LABEL_37:
        v34 += (unsigned __int64)v18[2] << 16;
        goto LABEL_38;
      }
      if ( v7 != 4 )
      {
LABEL_39:
        if ( *((_BYTE *)a3 + a4 - 1) )
        {
          v138 = __clz(*((unsigned __int8 *)a3 + a4 - 1)) - 8 * v7 + 41;
          goto LABEL_41;
        }
        return -20;
      }
    }
    v34 += (unsigned __int64)v18[3] << 24;
    goto LABEL_37;
  }
  v22 = *(_QWORD *)((char *)a3 + a4 - 8);
  v139 = (unsigned __int64)a3 + a4 - 8;
  v137 = v22;
  if ( !HIBYTE(v22) )
    return -1;
  v138 = 8 - (__clz(HIBYTE(v22)) ^ 0x1F);
  if ( v7 > 0xFFFFFFFFFFFFFF88LL )
    return v7;
LABEL_41:
  sub_1004D1790(&v135, &v137, v16);
  sub_1004D1790(&v133, &v137, v16);
  v35 = v138;
  if ( v138 > 0x40 )
    return -20;
  v36 = (__int64 *)v139;
  v37 = (unsigned __int64)v141;
  if ( v139 >= (unsigned __int64)v141 )
  {
    v36 = (__int64 *)(v139 - ((unsigned __int64)v138 >> 3));
    v35 = v138 & 7;
    v38 = (__int64 *)v140;
    v47 = v36;
LABEL_89:
    v40 = *v47;
    v42 = v135;
    v41 = v136;
    v44 = v133;
    v43 = v134;
    goto LABEL_90;
  }
  v38 = (__int64 *)v140;
  if ( (unsigned __int8 *)v139 == v140 )
  {
    v47 = (__int64 *)&v137;
    v38 = (__int64 *)v139;
    goto LABEL_89;
  }
  v39 = (unsigned __int64)v138 >> 3;
  if ( v139 - v39 >= (unsigned __int64)v140 )
    v39 = (unsigned int)v39;
  else
    v39 = (unsigned int)(v139 - (_DWORD)v140);
  v36 = (__int64 *)(v139 - v39);
  v35 = v138 - 8 * v39;
  v40 = *(_QWORD *)(v139 - v39);
  v42 = v135;
  v41 = v136;
  v44 = v133;
  v43 = v134;
  if ( v35 <= 0x40 )
  {
LABEL_90:
    v45 = a1;
    while ( 1 )
    {
      if ( (unsigned __int64)v36 >= v37 )
      {
        LODWORD(v90) = v35 >> 3;
        v35 &= 7u;
        v91 = 1;
      }
      else
      {
        if ( v36 == v38 )
          goto LABEL_101;
        v90 = v35 >> 3;
        v91 = (__int64 *)((char *)v36 - v90) >= v38;
        if ( (__int64 *)((char *)v36 - v90) < v38 )
          LODWORD(v90) = (_DWORD)v36 - (_DWORD)v38;
        v35 -= 8 * v90;
      }
      v36 = (__int64 *)((char *)v36 - (unsigned int)v90);
      v40 = *v36;
      if ( (unsigned __int64)v45 >= v21 || !v91 )
        goto LABEL_101;
      v92 = (unsigned __int16 *)(v41 + 4 * v42);
      v93 = *v92;
      v94 = *((_BYTE *)v92 + 2);
      LODWORD(v92) = *((unsigned __int8 *)v92 + 3);
      v95 = (unsigned __int64)(v40 << v35) >> -(char)v92;
      v96 = v35 + (_DWORD)v92;
      *v45 = v94;
      v97 = (unsigned __int16 *)(v43 + 4 * v44);
      v98 = *v97;
      v99 = *((_BYTE *)v97 + 2);
      LODWORD(v97) = *((unsigned __int8 *)v97 + 3);
      v100 = (unsigned __int64)(v40 << v96) >> -(char)v97;
      v101 = v96 + (_DWORD)v97;
      v45[1] = v99;
      v102 = (unsigned __int16 *)(v41 + 4 * v95 + 4 * v93);
      v103 = *v102;
      v104 = *((_BYTE *)v102 + 2);
      LODWORD(v102) = *((unsigned __int8 *)v102 + 3);
      v105 = (unsigned __int64)(v40 << v101) >> -(char)v102;
      v106 = v101 + (_DWORD)v102;
      v42 = v105 + v103;
      v45[2] = v104;
      v107 = (unsigned __int16 *)(v43 + 4 * v100 + 4 * v98);
      v108 = *v107;
      v109 = *((_BYTE *)v107 + 2);
      LODWORD(v107) = *((unsigned __int8 *)v107 + 3);
      v110 = (unsigned __int64)(v40 << v106) >> -(char)v107;
      v35 = v106 + (_DWORD)v107;
      v44 = v110 + v108;
      v45[3] = v109;
      v45 += 4;
      if ( v35 > 0x40 )
      {
        v36 = (__int64 *)&unk_100673DA8;
        goto LABEL_101;
      }
    }
  }
  v36 = (__int64 *)&unk_100673DA8;
  v45 = a1;
LABEL_101:
  v111 = (unsigned __int64)(v20 - 2);
  if ( v45 > v20 - 2 )
    return -70;
  v112 = (_BYTE *)(v45 - a1);
  for ( j = v45 + 1; ; j += 2 )
  {
    v114 = (unsigned __int16 *)(v41 + 4 * v42);
    v115 = *v114;
    v116 = *((_BYTE *)v114 + 2);
    v117 = *((unsigned __int8 *)v114 + 3);
    v118 = v35 + v117;
    *(j - 1) = v116;
    if ( v35 + v117 > 0x40 )
    {
      v129 = (_BYTE *)(v43 + 4 * v44 + 2);
      v130 = 2;
      goto LABEL_130;
    }
    if ( (unsigned __int64)v36 >= v37 )
    {
      LODWORD(v119) = v118 >> 3;
      v118 &= 7u;
LABEL_111:
      v36 = (__int64 *)((char *)v36 - (unsigned int)v119);
      v120 = *v36;
      goto LABEL_112;
    }
    if ( v36 != v38 )
    {
      v119 = v118 >> 3;
      if ( (__int64 *)((char *)v36 - v119) < v38 )
        LODWORD(v119) = (_DWORD)v36 - (_DWORD)v38;
      v118 -= 8 * v119;
      goto LABEL_111;
    }
    v120 = v40;
LABEL_112:
    if ( (unsigned __int64)j > v111 )
      return -70;
    v42 = ((unsigned __int64)(v40 << v35) >> -(char)v117) + v115;
    v121 = (unsigned __int16 *)(v43 + 4 * v44);
    v122 = *v121;
    v123 = *((_BYTE *)v121 + 2);
    v124 = *((unsigned __int8 *)v121 + 3);
    v35 = v118 + v124;
    *j = v123;
    if ( v118 + v124 > 0x40 )
      break;
    if ( (unsigned __int64)v36 >= v37 )
    {
      LODWORD(v125) = v35 >> 3;
      v35 &= 7u;
    }
    else
    {
      if ( v36 == v38 )
      {
        v40 = v120;
        goto LABEL_121;
      }
      v125 = v35 >> 3;
      if ( (__int64 *)((char *)v36 - v125) < v38 )
        LODWORD(v125) = (_DWORD)v36 - (_DWORD)v38;
      v35 -= 8 * v125;
    }
    v36 = (__int64 *)((char *)v36 - (unsigned int)v125);
    v40 = *v36;
LABEL_121:
    v44 = ((unsigned __int64)(v120 << v118) >> -(char)v124) + v122;
    v112 += 2;
    v126 = j + 1;
    if ( (unsigned __int64)v126 > v111 )
      return -70;
  }
  v129 = (_BYTE *)(v41 + 4 * v42 + 2);
  ++j;
  v130 = 3;
LABEL_130:
  *j = *v129;
  return (__int64)&v112[v130];
}
