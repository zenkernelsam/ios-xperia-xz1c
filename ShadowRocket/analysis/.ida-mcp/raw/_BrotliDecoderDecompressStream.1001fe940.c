// _BrotliDecoderDecompressStream @ 0x1001fe940
__int64 __fastcall BrotliDecoderDecompressStream(
        __int64 a1,
        _QWORD *a2,
        _BYTE **a3,
        _QWORD *a4,
        _QWORD *a5,
        _QWORD *a6)
{
  _QWORD *v6; // x22
  _QWORD *v7; // x24
  _BYTE *v13; // x8
  __int64 v14; // x1
  __int64 v15; // x25
  _DWORD *v16; // x26
  __int64 v17; // x0
  __int64 v18; // x8
  __int64 v19; // x8
  __int64 v20; // x8
  __int64 v21; // x9
  int v22; // w8
  _QWORD *v23; // x27
  __int64 v24; // x26
  int v25; // w8
  __int64 v26; // x9
  unsigned __int64 v27; // x10
  unsigned __int8 *v28; // x11
  unsigned __int64 v29; // x10
  __int128 v30; // t2
  __int64 i; // x8
  int v32; // w0
  __int16 v33; // w8
  unsigned __int64 v34; // x9
  int v35; // w10
  int v36; // w12
  int v37; // w8
  int v38; // w9
  int v39; // w8
  int v40; // w9
  __int64 v41; // x10
  unsigned __int64 v42; // x11
  unsigned __int8 *v43; // x12
  __int128 v44; // t2
  __int64 v45; // x8
  int v46; // w8
  int v47; // w8
  __int64 v48; // x9
  unsigned __int64 v49; // x10
  unsigned __int8 *v50; // x11
  unsigned __int64 v51; // x10
  __int128 v52; // t2
  int v53; // w8
  __int64 v54; // x9
  __int64 v55; // x26
  __int64 v56; // x8
  __int64 v57; // x9
  __int64 v58; // x0
  int v59; // w8
  __int64 v60; // x9
  unsigned __int64 v61; // x10
  unsigned __int8 *v62; // x12
  unsigned __int64 v63; // x10
  __int128 v64; // t2
  int v65; // w11
  __int64 v66; // x0
  __int16 v67; // w8
  int v68; // w9
  int v69; // w10
  __int64 v70; // x11
  unsigned __int64 v71; // x9
  int v72; // w8
  __int64 v73; // x0
  int v74; // w9
  __int64 v75; // x11
  unsigned __int64 v76; // x10
  unsigned __int8 *v77; // x12
  unsigned __int64 v78; // x10
  __int128 v79; // t2
  __int64 v80; // x8
  unsigned __int64 v81; // x9
  __int64 v82; // x10
  __int64 v83; // x11
  unsigned __int64 v84; // x13
  __int64 v85; // x12
  char v86; // w15
  bool v87; // cf
  int v88; // w9
  __int16 v89; // w10
  int v90; // w11
  __int64 v91; // x8
  __int64 v92; // x28
  int v93; // w11
  unsigned int v94; // w9
  int v95; // w10
  unsigned int v96; // w11
  unsigned int v97; // w10
  int v98; // w8
  int v99; // w10
  int v100; // w8
  int v101; // w22
  int v102; // w22
  unsigned __int64 v103; // x11
  unsigned __int8 *v104; // x9
  unsigned int v105; // w10
  unsigned int v106; // w9
  int v107; // w10
  unsigned int v108; // w11
  __int64 v109; // x12
  unsigned __int64 v110; // x13
  unsigned __int8 *v111; // x14
  unsigned __int64 v112; // x13
  __int128 v113; // t2
  int v114; // w9
  int v115; // w9
  void *v116; // x2
  __int64 v117; // x0
  __int64 v118; // x8
  __int64 v119; // x10
  unsigned __int64 v120; // x8
  __int64 v121; // x9
  __int64 v122; // x10
  int v123; // w0
  int v124; // w8
  int v125; // w9
  __int64 v126; // x10
  __int64 v127; // x11
  unsigned int v128; // w9
  __int64 v129; // x10
  _BYTE *v130; // x11
  __int64 v131; // x12
  int v132; // w12
  _BYTE *v133; // x8
  __int64 v134; // x9
  unsigned int v135; // w9
  int v137; // w8
  __int64 v138; // x11
  unsigned int v139; // w9
  __int64 v140; // x10
  _BYTE *v141; // x11
  __int64 v142; // x12
  __int64 v143; // x0
  unsigned int v144; // [xsp+4h] [xbp-ACh]
  __int64 v145; // [xsp+8h] [xbp-A8h]
  __int64 v146; // [xsp+10h] [xbp-A0h]
  __int64 v147; // [xsp+18h] [xbp-98h]
  __int64 v148; // [xsp+20h] [xbp-90h]
  _OWORD *v149; // [xsp+28h] [xbp-88h]
  _DWORD *v150; // [xsp+30h] [xbp-80h]
  _DWORD v151[2]; // [xsp+38h] [xbp-78h] BYREF

  v6 = a6;
  v7 = a5;
  if ( a6 )
    *a6 = *(_QWORD *)(a1 + 392);
  if ( (*(_DWORD *)(a1 + 116) & 0x80000000) != 0 )
    return 0;
  if ( *a4 )
  {
    if ( !a5 || !*a5 )
      return sub_1001FF7F4(a1, 4294967276LL);
  }
  else
  {
    v7 = 0;
  }
  if ( *(_DWORD *)(a1 + 72) )
  {
    v13 = (_BYTE *)(a1 + 64);
    v14 = 2;
  }
  else
  {
    *(_QWORD *)(a1 + 32) = *a2;
    v13 = *a3;
    v14 = 1;
  }
  v15 = a1 + 64;
  v16 = (_DWORD *)(a1 + 292);
  *(_QWORD *)(a1 + 24) = v13;
  v149 = (_OWORD *)(a1 + 5120);
  v147 = a1 + 176;
  v148 = a1 + 200;
  v145 = a1 + 280;
  v146 = a1 + 224;
  v150 = (_DWORD *)(a1 + 292);
LABEL_14:
  while ( 2 )
  {
    while ( 2 )
    {
      if ( (_DWORD)v14 == 1 )
      {
        switch ( *(_DWORD *)a1 )
        {
          case 0:
            v32 = sub_1001EB314(a1 + 8);
            v14 = 2;
            if ( !v32 )
              continue;
            v33 = *(_WORD *)(a1 + 5072);
            *(_WORD *)(a1 + 5072) = v33 & 0xFFDF;
            v34 = *(_QWORD *)(a1 + 8);
            v35 = *(_DWORD *)(a1 + 16);
            *(_DWORD *)(a1 + 16) = v35 + 1;
            if ( ((v34 >> v35) & 1) == 0 )
            {
              v37 = 16;
              goto LABEL_166;
            }
            *(_DWORD *)(a1 + 16) = v35 + 4;
            v36 = (v34 >> ((unsigned __int8)v35 + 1)) & 7;
            if ( v36 )
            {
              v37 = v36 + 17;
LABEL_166:
              *(_DWORD *)(a1 + 5076) = v37;
              v46 = 2;
              goto LABEL_170;
            }
            *(_DWORD *)(a1 + 16) = v35 + 7;
            v132 = (v34 >> ((unsigned __int8)v35 + 4)) & 7;
            if ( !v132 )
            {
              v37 = 17;
              goto LABEL_166;
            }
            if ( v132 != 1 )
            {
              v37 = v132 | 8;
              goto LABEL_166;
            }
            v14 = 4294967283LL;
            if ( (v33 & 0x20) != 0 )
            {
              *(_DWORD *)(a1 + 16) = v35 + 8;
              if ( ((v34 >> ((unsigned __int8)v35 + 7)) & 1) == 0 )
              {
                *(_WORD *)(a1 + 5072) = v33;
                v14 = 1;
                *(_DWORD *)a1 = 1;
              }
            }
            continue;
          case 1:
            v25 = *(_DWORD *)(a1 + 16);
            if ( (unsigned int)(v25 - 59) >= 6 )
            {
              v29 = *(_QWORD *)(a1 + 8);
            }
            else
            {
              v26 = *(_QWORD *)(a1 + 32);
              v14 = 2;
              if ( !v26 )
                continue;
              v27 = *(_QWORD *)(a1 + 8);
              *(_QWORD *)(a1 + 8) = v27 >> 8;
              v28 = *(unsigned __int8 **)(a1 + 24);
              *((_QWORD *)&v30 + 1) = *v28;
              *(_QWORD *)&v30 = v27;
              v29 = v30 >> 8;
              *(_QWORD *)(a1 + 8) = v29;
              v25 -= 8;
              *(_QWORD *)(a1 + 24) = v28 + 1;
              *(_QWORD *)(a1 + 32) = v26 - 1;
            }
            v21 = (v29 >> v25) & 0x3F;
            *(_DWORD *)(a1 + 5076) = v21;
            *(_DWORD *)(a1 + 16) = v25 + 6;
            v14 = 4294967283LL;
            if ( (unsigned int)(v21 - 31) < 0xFFFFFFEB )
              continue;
            *(_DWORD *)a1 = 2;
LABEL_82:
            *(_DWORD *)(a1 + 80) = (1 << v21) - 16;
            v66 = (*(__int64 (__fastcall **)(_QWORD, __int64))(a1 + 40))(*(_QWORD *)(a1 + 56), 12336);
            *(_QWORD *)(a1 + 248) = v66;
            v14 = 4294967266LL;
            if ( !v66 )
              continue;
            *(_QWORD *)(a1 + 256) = v66 + 7584;
            *(_DWORD *)a1 = 3;
LABEL_84:
            sub_10020CC48(a1);
            *(_DWORD *)a1 = 4;
LABEL_85:
            v14 = sub_1001FF94C(a1, a1 + 8);
            if ( (_DWORD)v14 != 1 )
              continue;
            v67 = *(_WORD *)(a1 + 5072);
            if ( (v67 & 6) == 0 )
              goto LABEL_90;
            v68 = *(_DWORD *)(a1 + 16);
            v69 = -v68 & 7;
            if ( v69 )
            {
              v70 = *(_QWORD *)(a1 + 8) >> v68;
              *(_DWORD *)(a1 + 16) = v69 + v68;
              v14 = 4294967282LL;
              if ( ((unsigned int)v70 & ~(-1 << v69)) != 0 )
                continue;
            }
            if ( (v67 & 4) != 0 )
            {
              v46 = 12;
            }
            else
            {
LABEL_90:
              if ( !*(_DWORD *)(a1 + 272) )
                goto LABEL_169;
              sub_1001FFE14(a1, v14);
              if ( (*(_WORD *)(a1 + 5072) & 2) == 0 )
              {
                *(_QWORD *)a1 = 17;
                v14 = 1;
                continue;
              }
              v46 = 11;
            }
            goto LABEL_170;
          case 2:
            LODWORD(v21) = *(_DWORD *)(a1 + 5076);
            goto LABEL_82;
          case 3:
            goto LABEL_84;
          case 4:
            goto LABEL_85;
          case 5:
            v47 = *(_DWORD *)(a1 + 16);
            if ( (unsigned int)(v47 - 59) >= 6 )
            {
              v51 = *(_QWORD *)(a1 + 8);
            }
            else
            {
              v48 = *(_QWORD *)(a1 + 32);
              v14 = 2;
              if ( !v48 )
                continue;
              v49 = *(_QWORD *)(a1 + 8);
              *(_QWORD *)(a1 + 8) = v49 >> 8;
              v50 = *(unsigned __int8 **)(a1 + 24);
              *((_QWORD *)&v52 + 1) = *v50;
              *(_QWORD *)&v52 = v49;
              v51 = v52 >> 8;
              *(_QWORD *)(a1 + 8) = v51;
              v47 -= 8;
              *(_QWORD *)(a1 + 24) = v50 + 1;
              *(_QWORD *)(a1 + 32) = v48 - 1;
            }
            v71 = v51 >> v47;
            *(_DWORD *)(a1 + 16) = v47 + 6;
            v72 = (v51 >> v47) & 3;
            *(_DWORD *)(a1 + 328) = v72;
            *(_DWORD *)(a1 + 332) = ((((unsigned int)v71 >> 2) & 0xF) << v72) + 16;
            *(_DWORD *)(a1 + 336) = ~(-1 << v72);
            v73 = (*(__int64 (__fastcall **)(_QWORD, _QWORD))(a1 + 40))(
                    *(_QWORD *)(a1 + 56),
                    *(unsigned int *)(a1 + 292));
            *(_QWORD *)(a1 + 5096) = v73;
            v14 = 4294967275LL;
            if ( !v73 )
              continue;
            LODWORD(i) = 0;
            *(_QWORD *)a1 = 6;
LABEL_99:
            LODWORD(v57) = *v16;
            if ( (int)i < *v16 )
            {
              for ( i = (int)i; i < v57; ++i )
              {
                v74 = *(_DWORD *)(a1 + 16);
                if ( (unsigned int)(v74 - 63) >= 2 )
                {
                  v78 = *(_QWORD *)(a1 + 8);
                }
                else
                {
                  v75 = *(_QWORD *)(a1 + 32);
                  if ( !v75 )
                  {
                    *(_DWORD *)(a1 + 4) = i;
LABEL_164:
                    v14 = 2;
                    goto LABEL_14;
                  }
                  v76 = *(_QWORD *)(a1 + 8);
                  *(_QWORD *)(a1 + 8) = v76 >> 8;
                  v77 = *(unsigned __int8 **)(a1 + 24);
                  *((_QWORD *)&v79 + 1) = *v77;
                  *(_QWORD *)&v79 = v76;
                  v78 = v79 >> 8;
                  *(_QWORD *)(a1 + 8) = v78;
                  v74 -= 8;
                  *(_QWORD *)(a1 + 24) = v77 + 1;
                  *(_QWORD *)(a1 + 32) = v75 - 1;
                }
                *(_DWORD *)(a1 + 16) = v74 + 2;
                *(_BYTE *)(*(_QWORD *)(a1 + 5096) + i) = (v78 >> v74) & 3;
                v57 = *(int *)(a1 + 292);
              }
            }
            *(_DWORD *)a1 = 21;
LABEL_107:
            v14 = sub_100200B04((unsigned int)((_DWORD)v57 << 6), a1 + 5084, a1 + 5088, a1);
            if ( (_DWORD)v14 == 1 )
            {
              *v149 = 0u;
              v149[1] = 0u;
              v80 = (unsigned int)*v16;
              if ( (_DWORD)v80 )
              {
                v81 = 0;
                v82 = *(_QWORD *)(a1 + 5088);
                v83 = v82;
                do
                {
                  v84 = 0;
                  v85 = 0;
                  do
                  {
                    v86 = *(_BYTE *)(v82 + (v81 << 6));
                    v85 |= (unsigned __int8)(*(_BYTE *)(v83 + v84 + 1) ^ v86
                                           | *(_BYTE *)(v83 + v84 + 2) ^ v86
                                           | *(_BYTE *)(v82 + (v84 | (v81 << 6))) ^ v86
                                           | *(_BYTE *)(v82 + (v84 | (v81 << 6)) + 3) ^ v86);
                    v87 = v84 >= 0x3C;
                    v84 += 4LL;
                  }
                  while ( !v87 );
                  if ( !v85 )
                    *(_DWORD *)((char *)v149 + ((v81 >> 3) & 0x1FFFFFFFFFFFFFFCLL)) |= 1 << v81;
                  ++v81;
                  v83 += 64;
                }
                while ( v81 != v80 );
              }
              *(_DWORD *)a1 = 22;
LABEL_117:
              v88 = *(_DWORD *)(a1 + 332);
              v89 = *(_WORD *)(a1 + 5072);
              if ( (v89 & 0x20) != 0 )
                v90 = 62;
              else
                v90 = 24;
              v91 = *(unsigned int *)(a1 + 328);
              v92 = (unsigned int)((v90 << (v91 + 1)) + v88);
              v93 = (v90 << (v91 + 1)) + v88;
              if ( (v89 & 0x20) != 0 )
              {
                v94 = v88 - 16;
                v95 = 1 << v91;
                v96 = dword_1005675DC[v91];
                if ( v96 <= v94 )
                {
                  v97 = v96 + v95;
                  v98 = dword_1005675EC[v91];
                  v87 = v97 >= v94;
                  v99 = v98 + v97;
                  v100 = v98 + v94;
                  if ( v87 )
                    v93 = v99;
                  else
                    v93 = v100;
                }
                else
                {
                  v93 = v95 + v94 + dword_1005675EC[v91];
                }
              }
              v144 = v93;
              v14 = sub_100200B04((unsigned int)(4 * *(_DWORD *)(a1 + 300)), a1 + 340, a1 + 344, a1);
              if ( (_DWORD)v14 == 1 )
              {
                v23 = v6;
                v24 = v147;
                v101 = sub_10020CD58(a1, v147, 256, 256, *(unsigned int *)(a1 + 5084));
                v102 = v101 & sub_10020CD58(a1, v148, 704, 704, *(unsigned int *)(a1 + 296));
                if ( (v102 & (unsigned int)sub_10020CD58(a1, v146, v92, v144, *(unsigned int *)(a1 + 340)) & 1) == 0 )
                {
                  v143 = a1;
                  v14 = 4294967274LL;
                  return sub_1001FF7F4(v143, v14);
                }
                v22 = 0;
                *(_QWORD *)a1 = 23;
LABEL_144:
                if ( *(_DWORD *)(a1 + 5048) == 1 )
                {
                  v115 = *(_DWORD *)(a1 + 2172);
                }
                else
                {
                  v115 = 0;
                  *(_QWORD *)(a1 + 2176) = *(_QWORD *)(v24 + 8);
                  *(_DWORD *)(a1 + 2172) = 0;
                  *(_DWORD *)(a1 + 5048) = 1;
                }
                v6 = v23;
                if ( v115 >= *(unsigned __int16 *)(v24 + 20) )
                {
LABEL_152:
                  *(_DWORD *)(a1 + 5048) = 0;
                  *(_DWORD *)(a1 + 4) = v22 + 1;
                  v14 = 1;
                  v16 = v150;
                  if ( v22 < 2 )
                    continue;
                  v120 = *(unsigned int *)(a1 + 308);
                  v121 = (unsigned int)((_DWORD)v120 << 6);
                  v122 = *(_QWORD *)(a1 + 5088);
                  *(_QWORD *)(a1 + 160) = v122 + v121;
                  *(_DWORD *)(a1 + 264) = (*(_DWORD *)((char *)v149 + ((v120 >> 3) & 0x1FFFFFFC)) >> v120) & 1;
                  *(_QWORD *)(a1 + 352) = *(_QWORD *)(*(_QWORD *)(a1 + 176)
                                                    + 8LL * *(unsigned __int8 *)(v122 + (unsigned int)v121));
                  *(_QWORD *)(a1 + 152) = (char *)&unk_1005675FC
                                        + 512 * (unsigned __int64)(*(_BYTE *)(*(_QWORD *)(a1 + 5096) + v120) & 3);
                  *(_QWORD *)(a1 + 168) = *(_QWORD *)(a1 + 344);
                  *(_QWORD *)(a1 + 144) = **(_QWORD **)(a1 + 200);
                  v123 = sub_100200F24(a1, 1);
                  v14 = 4294967269LL;
                  if ( !v123 )
                    continue;
LABEL_154:
                  v46 = 7;
LABEL_170:
                  *(_DWORD *)a1 = v46;
                  v14 = 1;
                  continue;
                }
                v116 = *(void **)(a1 + 2176);
                while ( 1 )
                {
                  v117 = sub_1002001C4(*(unsigned __int16 *)(v24 + 16), *(unsigned __int16 *)(v24 + 18), v116);
                  if ( (_DWORD)v117 != 1 )
                    break;
                  v118 = *(_QWORD *)(a1 + 2176);
                  v119 = *(int *)(a1 + 2172);
                  *(_QWORD *)(*(_QWORD *)v24 + 8 * v119) = v118;
                  v116 = (void *)(v118 + 4LL * v151[1]);
                  *(_QWORD *)(a1 + 2176) = v116;
                  *(_DWORD *)(a1 + 2172) = v119 + 1;
                  if ( (int)v119 + 1 >= *(unsigned __int16 *)(v24 + 20) )
                  {
                    v22 = *(_DWORD *)(a1 + 4);
                    goto LABEL_152;
                  }
                }
                v14 = v117;
                v16 = v150;
              }
            }
            continue;
          case 6:
            LODWORD(i) = *(_DWORD *)(a1 + 4);
            goto LABEL_99;
          case 7:
          case 8:
          case 9:
          case 0xA:
            v14 = sub_100200FD4(a1);
            if ( (_DWORD)v14 == 2 )
              v14 = sub_1002019F0(a1, v14);
            continue;
          case 0xB:
            v14 = sub_1001FFE80(a4, v7, v6, a1);
            if ( (_DWORD)v14 == 1 )
              *(_DWORD *)a1 = 14;
            continue;
          case 0xC:
            v38 = *(_DWORD *)(a1 + 272);
            if ( v38 < 1 )
              goto LABEL_169;
            v39 = *(_DWORD *)(a1 + 16);
            v40 = v38 + 1;
            do
            {
              if ( (unsigned int)(v39 - 57) <= 7 )
              {
                v41 = *(_QWORD *)(a1 + 32);
                if ( !v41 )
                  goto LABEL_164;
                v42 = *(_QWORD *)(a1 + 8);
                *(_QWORD *)(a1 + 8) = v42 >> 8;
                v43 = *(unsigned __int8 **)(a1 + 24);
                *((_QWORD *)&v44 + 1) = *v43;
                *(_QWORD *)&v44 = v42;
                *(_QWORD *)(a1 + 8) = v44 >> 8;
                v39 -= 8;
                *(_QWORD *)(a1 + 24) = v43 + 1;
                *(_QWORD *)(a1 + 32) = v41 - 1;
              }
              v39 += 8;
              *(_DWORD *)(a1 + 16) = v39;
              *(_DWORD *)(a1 + 272) = v40 - 2;
              --v40;
            }
            while ( v40 > 1 );
LABEL_169:
            v46 = 14;
            goto LABEL_170;
          case 0xD:
          case 0xF:
          case 0x10:
            v14 = sub_1001FF808(a1, a4, v7, v6, 0);
            if ( (_DWORD)v14 != 1 )
              continue;
            sub_1002024E8(a1, v14);
            if ( *(_DWORD *)(a1 + 88) == 1 << *(_DWORD *)(a1 + 5076) )
              *(_DWORD *)(a1 + 84) = *(_DWORD *)(a1 + 80);
            if ( *(_DWORD *)a1 == 16 )
            {
              v46 = 10;
              goto LABEL_170;
            }
            if ( *(_DWORD *)a1 == 15 )
            {
              if ( *(_DWORD *)(a1 + 272) )
                goto LABEL_154;
            }
            else
            {
              if ( *(_DWORD *)(a1 + 4) )
              {
                v46 = 8;
                goto LABEL_170;
              }
              if ( *(_DWORD *)(a1 + 272) )
              {
                v46 = 9;
                goto LABEL_170;
              }
            }
            goto LABEL_169;
          case 0xE:
            v14 = 4294967286LL;
            if ( (*(_DWORD *)(a1 + 272) & 0x80000000) != 0 )
              continue;
            sub_10020CC9C(a1, 4294967286LL);
            if ( (*(_WORD *)(a1 + 5072) & 1) == 0 )
            {
              v46 = 3;
              goto LABEL_170;
            }
            v124 = *(_DWORD *)(a1 + 16);
            v125 = -v124 & 7;
            if ( v125 )
            {
              v126 = *(_QWORD *)(a1 + 8) >> v124;
              v124 += v125;
              *(_DWORD *)(a1 + 16) = v124;
              v14 = 4294967281LL;
              if ( ((unsigned int)v126 & ~(-1 << v125)) != 0 )
                continue;
            }
            if ( !*(_DWORD *)(a1 + 72) )
            {
              v127 = (unsigned int)(64 - v124) >> 3;
              v128 = (64 - v124) & 0xFFFFFFF8;
              v129 = *(_QWORD *)(a1 + 32) + v127;
              v130 = (_BYTE *)(*(_QWORD *)(a1 + 24) - v127);
              *(_QWORD *)(a1 + 24) = v130;
              *(_QWORD *)(a1 + 32) = v129;
              if ( v128 == 64 )
                v131 = 0;
              else
                v131 = *(_QWORD *)(a1 + 8) << v128;
              *(_QWORD *)(a1 + 8) = v131;
              *(_DWORD *)(a1 + 16) = v128 + v124;
              *a2 = v129;
              *a3 = v130;
            }
            *(_DWORD *)a1 = 24;
LABEL_184:
            if ( *(_QWORD *)(a1 + 128) )
            {
              v14 = sub_1001FF808(a1, a4, v7, v6, 1);
              if ( (_DWORD)v14 != 1 )
                continue;
            }
            v143 = a1;
            v14 = 1;
            return sub_1001FF7F4(v143, v14);
          case 0x11:
            v45 = *(int *)(a1 + 4);
            if ( (int)v45 >= 3 )
            {
              v46 = 5;
              goto LABEL_170;
            }
            v14 = sub_100200014(a1, a1 + 8, &v16[v45]);
            if ( (_DWORD)v14 != 1 )
              continue;
            ++v16[*(int *)(a1 + 4)];
            v53 = *(_DWORD *)(a1 + 4);
            if ( v16[v53] <= 1u )
            {
              *(_DWORD *)(a1 + 4) = v53 + 1;
              v14 = 1;
              continue;
            }
            v54 = v53;
            *(_DWORD *)a1 = 18;
LABEL_64:
            v14 = sub_1002001C4(v16[v54] + 2, v16[v54] + 2, (void *)(*(_QWORD *)(a1 + 248) + 2528LL * v53));
            if ( (_DWORD)v14 != 1 )
              continue;
            *(_DWORD *)a1 = 19;
LABEL_66:
            v14 = sub_1002001C4(26, 26, (void *)(*(_QWORD *)(a1 + 256) + 1584LL * *(int *)(a1 + 4)));
            if ( (_DWORD)v14 != 1 )
              continue;
            *(_DWORD *)a1 = 20;
LABEL_68:
            v55 = *(int *)(a1 + 4);
            if ( *(_DWORD *)(a1 + 5068) )
            {
              v56 = *(unsigned int *)(a1 + 276);
            }
            else
            {
              v58 = *(_QWORD *)(a1 + 256) + 1584LL * (int)v55;
              v59 = *(_DWORD *)(a1 + 16);
              if ( (unsigned int)(v59 - 50) >= 0xF )
              {
                v63 = *(_QWORD *)(a1 + 8);
LABEL_130:
                v103 = v63 >> v59;
                v104 = (unsigned __int8 *)(v58 + 4LL * (unsigned __int8)(v63 >> v59));
                v105 = *v104;
                if ( v105 >= 9 )
                {
                  v59 += 8;
                  v104 += 4 * *((unsigned __int16 *)v104 + 1)
                        + 4 * (BYTE1(v103) & (unsigned __int8)~(unsigned __int8)(-1 << (v105 - 8)) & 0x7F);
                  v105 = *v104;
                }
                *(_DWORD *)(a1 + 16) = v59 + v105;
                v56 = *((unsigned __int16 *)v104 + 1);
              }
              else
              {
                v60 = *(_QWORD *)(a1 + 32) - 1LL;
                while ( v60 != -1 )
                {
                  v61 = *(_QWORD *)(a1 + 8);
                  *(_QWORD *)(a1 + 8) = v61 >> 8;
                  v62 = *(unsigned __int8 **)(a1 + 24);
                  *((_QWORD *)&v64 + 1) = *v62;
                  *(_QWORD *)&v64 = v61;
                  v63 = v64 >> 8;
                  *(_QWORD *)(a1 + 8) = v63;
                  v65 = v59 - 8;
                  *(_DWORD *)(a1 + 16) = v59 - 8;
                  *(_QWORD *)(a1 + 24) = v62 + 1;
                  *(_QWORD *)(a1 + 32) = v60--;
                  LODWORD(v62) = v59 - 58;
                  v59 -= 8;
                  if ( (unsigned int)v62 >= 0xF )
                  {
                    v59 = v65;
                    goto LABEL_130;
                  }
                }
                if ( !(unsigned int)sub_100202528(v58, a1 + 8, v151) )
                {
LABEL_141:
                  v14 = 2;
                  v16 = v150;
                  continue;
                }
                v56 = v151[0];
              }
            }
            v106 = *((unsigned __int8 *)&unk_100567574 + 4 * v56 + 2);
            v107 = *(_DWORD *)(a1 + 16);
            v108 = 64 - v107;
            if ( 64 - v107 >= v106 )
            {
              v112 = *(_QWORD *)(a1 + 8);
LABEL_139:
              *(_DWORD *)(a1 + 16) = v107 + v106;
              *(_DWORD *)(v145 + 4 * v55) = ((v112 >> v107) & ~(-1 << v106))
                                          + *((unsigned __int16 *)&unk_100567574 + 2 * v56);
              *(_DWORD *)(a1 + 5068) = 0;
              v114 = *(_DWORD *)(a1 + 4) + 1;
              *(_DWORD *)a1 = 17;
              *(_DWORD *)(a1 + 4) = v114;
              v14 = 1;
              v16 = v150;
              continue;
            }
            v109 = *(_QWORD *)(a1 + 32) - 1LL;
            while ( v109 != -1 )
            {
              v110 = *(_QWORD *)(a1 + 8);
              *(_QWORD *)(a1 + 8) = v110 >> 8;
              v111 = *(unsigned __int8 **)(a1 + 24);
              *((_QWORD *)&v113 + 1) = *v111;
              *(_QWORD *)&v113 = v110;
              v112 = v113 >> 8;
              *(_QWORD *)(a1 + 8) = v112;
              v107 -= 8;
              *(_DWORD *)(a1 + 16) = v107;
              *(_QWORD *)(a1 + 24) = v111 + 1;
              *(_QWORD *)(a1 + 32) = v109--;
              v108 += 8;
              if ( v108 >= v106 )
                goto LABEL_139;
            }
            *(_DWORD *)(a1 + 276) = v56;
            *(_DWORD *)(a1 + 5068) = 1;
            goto LABEL_141;
          case 0x12:
            v53 = *(_DWORD *)(a1 + 4);
            v54 = v53;
            goto LABEL_64;
          case 0x13:
            goto LABEL_66;
          case 0x14:
            goto LABEL_68;
          case 0x15:
            LODWORD(v57) = *v16;
            goto LABEL_107;
          case 0x16:
            goto LABEL_117;
          case 0x17:
            v22 = *(_DWORD *)(a1 + 4);
            if ( v22 )
            {
              v23 = v6;
              if ( v22 == 2 )
              {
                v24 = v146;
              }
              else
              {
                v24 = v148;
                if ( v22 != 1 )
                {
                  v143 = a1;
                  v14 = 4294967265LL;
                  return sub_1001FF7F4(v143, v14);
                }
              }
            }
            else
            {
              v23 = v6;
              v24 = v147;
            }
            goto LABEL_144;
          case 0x18:
            goto LABEL_184;
          default:
            continue;
        }
      }
      break;
    }
    if ( (_DWORD)v14 == 2 )
    {
      if ( *(_QWORD *)(a1 + 128) && (v17 = sub_1001FF808(a1, a4, v7, v6, 1), (v17 & 0x80000000) != 0) )
      {
        v14 = v17;
      }
      else
      {
        v18 = *(unsigned int *)(a1 + 72);
        if ( (_DWORD)v18 )
        {
          if ( !*(_QWORD *)(a1 + 32) )
          {
            *(_DWORD *)(a1 + 72) = 0;
            v20 = *a2;
            *(_QWORD *)(a1 + 24) = *a3;
            *(_QWORD *)(a1 + 32) = v20;
            v14 = 1;
            continue;
          }
          if ( *a2 )
          {
            *(_BYTE *)(v15 + v18) = **a3;
            v19 = (unsigned int)(*(_DWORD *)(a1 + 72) + 1);
            *(_DWORD *)(a1 + 72) = v19;
            *(_QWORD *)(a1 + 32) = v19;
            ++*a3;
            --*a2;
            v14 = 1;
            continue;
          }
        }
        else
        {
          v133 = *(_BYTE **)(a1 + 24);
          v134 = *(_QWORD *)(a1 + 32);
          *a3 = v133;
          *a2 = v134;
          if ( v134 )
          {
            v135 = 0;
            do
            {
              *(_BYTE *)(v15 + v135) = *v133;
              v135 = *(_DWORD *)(a1 + 72) + 1;
              *(_DWORD *)(a1 + 72) = v135;
              v133 = *a3 + 1;
              *a3 = v133;
            }
            while ( (*a2)-- != 1 );
          }
        }
        v14 = 2;
      }
    }
    else if ( *(_DWORD *)(a1 + 72) )
    {
      *(_DWORD *)(a1 + 72) = 0;
    }
    else
    {
      v137 = *(_DWORD *)(a1 + 16);
      v138 = (unsigned int)(64 - v137) >> 3;
      v139 = (64 - v137) & 0xFFFFFFF8;
      v140 = *(_QWORD *)(a1 + 32) + v138;
      v141 = (_BYTE *)(*(_QWORD *)(a1 + 24) - v138);
      *(_QWORD *)(a1 + 24) = v141;
      *(_QWORD *)(a1 + 32) = v140;
      if ( v139 == 64 )
        v142 = 0;
      else
        v142 = *(_QWORD *)(a1 + 8) << v139;
      *(_QWORD *)(a1 + 8) = v142;
      *(_DWORD *)(a1 + 16) = v139 + v137;
      *a2 = v140;
      *a3 = v141;
    }
    break;
  }
  v143 = a1;
  return sub_1001FF7F4(v143, v14);
}
