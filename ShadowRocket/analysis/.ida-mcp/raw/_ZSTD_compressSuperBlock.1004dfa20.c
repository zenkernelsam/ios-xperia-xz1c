// _ZSTD_compressSuperBlock @ 0x1004dfa20
__int64 __fastcall ZSTD_compressSuperBlock(__int64 a1, __int64 a2, __int64 a3, char *a4, unsigned __int64 a5, int a6)
{
  __int64 v11; // x20
  unsigned __int64 v12; // x21
  unsigned __int16 *v13; // x26
  unsigned __int16 *v14; // x13
  unsigned __int8 *v15; // x4
  __int64 v16; // x10
  size_t v17; // x5
  unsigned __int64 v18; // x23
  int v19; // w22
  __int64 v20; // x21
  __int64 v21; // x17
  unsigned __int64 v22; // x19
  void *v23; // x28
  unsigned __int64 v24; // x21
  __int64 v25; // x24
  __int64 v26; // x0
  __int64 v27; // x16
  unsigned __int16 *v28; // x28
  __int64 v29; // x25
  unsigned __int64 v30; // x0
  unsigned __int64 v31; // x0
  __int64 v32; // x8
  __int64 v33; // x27
  __int64 v34; // x25
  __int64 v35; // x26
  __int64 v36; // x0
  unsigned __int64 v37; // x9
  __int64 v38; // x14
  unsigned __int64 v39; // x10
  __int64 v40; // x25
  unsigned __int64 v41; // x8
  char *v42; // x1
  unsigned __int64 v43; // x2
  unsigned __int64 v44; // x5
  __int64 v45; // x8
  __int64 v46; // x9
  unsigned __int64 v47; // x8
  __int64 v48; // x25
  __int64 v49; // x10
  unsigned __int16 *v50; // x9
  __int64 v51; // x11
  size_t v53; // x19
  int v54; // w8
  unsigned __int64 v55; // x9
  __int64 v56; // x10
  unsigned __int64 v57; // x11
  __int64 v58; // x12
  __int64 v59; // x13
  __int64 v60; // x27
  __int64 v61; // x10
  __int64 v62; // x11
  __int64 v63; // x13
  __int64 v64; // x12
  __int64 v65; // x13
  unsigned __int64 v66; // x20
  __int64 v67; // x24
  __int64 v68; // x26
  unsigned __int8 *v69; // x22
  __int64 v70; // x23
  unsigned __int64 v71; // x0
  char *v72; // x1
  _BOOL4 v73; // w8
  __int64 v74; // x22
  unsigned __int64 v75; // x10
  unsigned __int16 *v76; // x11
  unsigned __int64 v77; // x12
  __int64 v78; // x14
  unsigned int v79; // t1
  __int64 v80; // x13
  __int64 v81; // x14
  int v82; // w27
  __int64 v83; // x23
  size_t v84; // x25
  unsigned __int64 v85; // x0
  char *v86; // x10
  __int64 v87; // x21
  __int64 v88; // x22
  char *v89; // x19
  size_t v90; // x2
  unsigned __int64 v91; // x8
  __int64 v92; // x19
  int v94; // w8
  int v95; // w8
  int v96; // w10
  int v97; // w13
  int v98; // w9
  unsigned __int64 v99; // x11
  int v100; // w14
  int v101; // w15
  int v102; // w14
  int v103; // w14
  unsigned int v104; // w15
  int v105; // [xsp+4Ch] [xbp-254h]
  _QWORD *__src; // [xsp+50h] [xbp-250h]
  unsigned __int8 *v107; // [xsp+58h] [xbp-248h]
  int v108[2]; // [xsp+60h] [xbp-240h]
  char *v109; // [xsp+68h] [xbp-238h]
  unsigned __int64 v110; // [xsp+70h] [xbp-230h]
  __int64 v111; // [xsp+78h] [xbp-228h]
  unsigned __int64 v112; // [xsp+80h] [xbp-220h]
  __int64 v113; // [xsp+88h] [xbp-218h]
  __int64 v114; // [xsp+90h] [xbp-210h]
  unsigned __int64 v115; // [xsp+98h] [xbp-208h]
  char *v116; // [xsp+A0h] [xbp-200h]
  size_t __n; // [xsp+A8h] [xbp-1F8h]
  unsigned __int64 v118; // [xsp+B0h] [xbp-1F0h]
  int v119; // [xsp+BCh] [xbp-1E4h]
  __int64 v120; // [xsp+C0h] [xbp-1E0h]
  unsigned __int8 *v121; // [xsp+C8h] [xbp-1D8h]
  char *v122; // [xsp+C8h] [xbp-1D8h]
  int v123[2]; // [xsp+D0h] [xbp-1D0h]
  int v124[2]; // [xsp+D0h] [xbp-1D0h]
  _QWORD *__dst; // [xsp+D8h] [xbp-1C8h]
  __int64 v126; // [xsp+E0h] [xbp-1C0h]
  _BOOL4 v127; // [xsp+ECh] [xbp-1B4h]
  int v128[2]; // [xsp+F0h] [xbp-1B0h]
  __int64 v129; // [xsp+F8h] [xbp-1A8h] BYREF
  int v130; // [xsp+100h] [xbp-1A0h]
  int v131; // [xsp+104h] [xbp-19Ch] BYREF
  _DWORD v132[34]; // [xsp+108h] [xbp-198h] BYREF
  __int64 v133; // [xsp+190h] [xbp-110h]
  int v134; // [xsp+198h] [xbp-108h]
  int v135; // [xsp+19Ch] [xbp-104h]
  int v136; // [xsp+1A0h] [xbp-100h]
  __int64 v137; // [xsp+230h] [xbp-70h]

  v11 = a1;
  v126 = a1 + 240;
  v12 = ZSTD_buildBlockEntropyStats(
          (_QWORD *)(a1 + 976),
          *(_DWORD **)(a1 + 3224),
          *(char **)(a1 + 3232),
          (_DWORD *)(a1 + 240),
          (__int64)v132,
          *(char **)(a1 + 3544),
          *(_QWORD *)(a1 + 3552));
  if ( v12 <= 0xFFFFFFFFFFFFFF88LL )
  {
    v110 = a5;
    __src = *(_QWORD **)(v11 + 3224);
    __dst = *(_QWORD **)(v11 + 3232);
    v119 = *(_DWORD *)(v11 + 8);
    v13 = *(unsigned __int16 **)(v11 + 976);
    v14 = *(unsigned __int16 **)(v11 + 984);
    v15 = *(unsigned __int8 **)(v11 + 992);
    v16 = *(_QWORD *)(v11 + 1000);
    v17 = v16 - (_QWORD)v15;
    v18 = *(_QWORD *)(v11 + 296) <= 0x53Cu ? 1340LL : *(_QWORD *)(v11 + 296);
    v19 = v132[0];
    v127 = v132[0] == 2;
    v120 = a2 + a3;
    *(_QWORD *)v128 = *(_QWORD *)(v11 + 1008);
    v20 = *(_QWORD *)(v11 + 1016);
    v21 = *(_QWORD *)(v11 + 1024);
    v22 = ((char *)v14 - (char *)v13) >> 3;
    v118 = *(_QWORD *)(v11 + 984);
    v111 = a2;
    v109 = a4;
    if ( v14 == v13 )
    {
      LODWORD(v26) = 1;
      v27 = a2;
      v116 = a4;
      v28 = *(unsigned __int16 **)(v11 + 976);
    }
    else
    {
      v107 = *(unsigned __int8 **)(v11 + 1000);
      *(_QWORD *)v108 = *(_QWORD *)(v11 + 976);
      v121 = *(unsigned __int8 **)(v11 + 992);
      *(_QWORD *)v123 = *(_QWORD *)(v11 + 1016);
      v105 = a6;
      v23 = *(void **)(v11 + 3544);
      v24 = *(_QWORD *)(v11 + 3552);
      LODWORD(v129) = 255;
      __n = v16 - (_QWORD)v15;
      if ( (unsigned int)(v132[0] - 2) < 2 )
      {
        v25 = v16 - (_QWORD)v15;
        v29 = v21;
        v30 = HIST_count_wksp(v23, (unsigned int *)&v129, v15, v16 - (_QWORD)v15, v23, v24);
        v21 = v29;
        if ( v30 <= 0xFFFFFFFFFFFFFF88LL )
        {
          v31 = HUF_estimateCompressedSize((__int64)__dst, (unsigned int *)v23, v129);
          v21 = v29;
          v32 = v133;
          if ( v19 != 2 )
            v32 = 0;
          v25 = v31 + v32 + 3;
        }
      }
      else if ( v132[0] )
      {
        v25 = v132[0] == 1;
      }
      else
      {
        v25 = v16 - (_QWORD)v15;
      }
      v33 = v21;
      v34 = sub_1004E070C(v135, v21, 31, v22, (int)__dst + 2064, 0, (int)&unk_10067503C, 5, 28, (__int64)v23);
      v35 = sub_1004E070C(
              v134,
              v128[0],
              35,
              v22,
              (int)__dst + 4288,
              (int)&unk_100675076,
              (int)&unk_10067509A,
              6,
              35,
              (__int64)v23);
      v20 = *(_QWORD *)v123;
      v36 = sub_1004E070C(
              v136,
              v123[0],
              52,
              v22,
              (int)__dst + 2836,
              (int)&unk_1006750E2,
              (int)&unk_100675118,
              6,
              52,
              (__int64)v23);
      v37 = v25 + v34 + v35 + v36 + v137 + 6;
      v15 = v121;
      if ( v107 == v121 )
      {
        v38 = 256;
        v39 = v110;
        v40 = v111;
        v13 = *(unsigned __int16 **)v108;
        v17 = __n;
      }
      else
      {
        v17 = __n;
        v38 = (v25 << 8) / __n;
        v39 = v110;
        v40 = v111;
        v13 = *(unsigned __int16 **)v108;
      }
      v41 = (v37 + (v18 >> 1)) / v18;
      if ( v41 <= 1 )
        v41 = 1;
      v14 = (unsigned __int16 *)v118;
      if ( v37 > v39 )
        return 0;
      v21 = v33;
      v115 = v41 - 1;
      if ( v41 == 1 )
      {
        LODWORD(v26) = 1;
        v27 = v40;
        v116 = v109;
        v28 = v13;
      }
      else
      {
        v42 = 0;
        v43 = ((v37 - v25) << 8) / v22;
        v26 = 1;
        v28 = v13;
        v116 = v109;
        v27 = v40;
        v44 = (v37 << 8) / v41;
        v113 = v11;
        v114 = v38;
        v112 = v44;
        while ( 1 )
        {
          v22 = ((char *)v14 - (char *)v28) >> 3;
          v45 = 30720;
          if ( v42 )
            v45 = 0;
          if ( v22 < 2 )
          {
            v48 = 1;
          }
          else
          {
            v46 = v28[2];
            v47 = v45 + v43 + v38 * v46;
            v48 = 1;
            if ( v47 <= v44 )
            {
              v49 = v46 + v28[3] + 3;
              v50 = v28 + 7;
              v48 = 1;
              while ( 1 )
              {
                v51 = *(v50 - 1);
                v47 += v43 + v38 * v51;
                v49 += v51 + *v50 + 3;
                if ( v47 > v44 && v47 < v49 << 8 )
                  break;
                v50 += 4;
                if ( v22 == ++v48 )
                {
                  v48 = ((char *)v14 - (char *)v28) >> 3;
                  break;
                }
              }
            }
          }
          if ( &v28[4 * v48] == v14 )
            break;
          v53 = 0;
          LODWORD(v129) = 0;
          v131 = 0;
          v54 = *(_DWORD *)(v11 + 1052);
          v55 = (unsigned __int64)v28 - *(_QWORD *)(v11 + 976);
          v56 = 2;
          v57 = v55;
          v58 = v48;
          do
          {
            v59 = v28[v56];
            if ( v54 == (unsigned int)(v57 >> 3) && *(_DWORD *)(v11 + 1048) == 1 )
              v59 |= 0x10000uLL;
            v53 += v59;
            v57 += 8LL;
            v56 += 4;
            --v58;
          }
          while ( v58 );
          v122 = v42;
          v60 = 0;
          v61 = 3;
          v62 = v48;
          do
          {
            v63 = v28[v61];
            v64 = v63 + 3;
            if ( v54 == (unsigned int)(v55 >> 3) )
            {
              v65 = v63 + 65539;
              if ( *(_DWORD *)(v11 + 1048) == 2 )
                v64 = v65;
            }
            v60 += v64;
            v55 += 8LL;
            v61 += 4;
            --v62;
          }
          while ( v62 );
          v66 = v43;
          *(_QWORD *)v124 = v26;
          v67 = v27;
          v68 = v21;
          v69 = v15;
          v70 = v20;
          v71 = sub_1004E02E0(
                  (int)__dst,
                  (int)v132,
                  (int)v28,
                  v48,
                  v15,
                  v53,
                  v128[0],
                  v20,
                  v21,
                  v126,
                  v27,
                  v120 - v27,
                  v119,
                  v127,
                  v26,
                  (__int64)&v129,
                  (__int64)&v131,
                  0);
          v12 = v71;
          if ( v71 > 0xFFFFFFFFFFFFFF88LL )
            return v12;
          v14 = (unsigned __int16 *)v118;
          v38 = v114;
          if ( v71 )
          {
            v15 = v69;
            v21 = v68;
            v72 = v122;
            v43 = v66;
            v44 = v112;
            if ( v71 >= v60 + v53 )
            {
              v27 = v67;
              v20 = v70;
              v26 = *(_QWORD *)v124;
            }
            else
            {
              v28 += 4 * v48;
              v116 += v60 + v53;
              v15 = &v69[v53];
              v27 = v67 + v71;
              v128[0] += v48;
              v20 = v70 + v48;
              v21 = v68 + v48;
              v73 = v127;
              if ( (_DWORD)v129 )
                v73 = 0;
              v127 = v73;
              if ( v131 )
                v26 = 0;
              else
                v26 = (unsigned int)v124[0];
            }
            v11 = v113;
          }
          else
          {
            v27 = v67;
            v15 = v69;
            v20 = v70;
            v21 = v68;
            v72 = v122;
            v26 = *(_QWORD *)v124;
            v43 = v66;
            v44 = v112;
            v11 = v113;
          }
          v42 = v72 + 1;
          if ( v42 == (char *)v115 )
          {
            v22 = (__int64)(v118 - (_QWORD)v28) >> 3;
            break;
          }
        }
        v13 = *(unsigned __int16 **)v108;
        v17 = v107 - v15;
      }
      a6 = v105;
    }
    LODWORD(v129) = 0;
    v131 = 0;
    if ( v14 == v28 )
    {
      v74 = 0;
    }
    else
    {
      v74 = 0;
      v75 = (unsigned __int64)v28 - *(_QWORD *)(v11 + 976);
      v76 = v28 + 3;
      v77 = v22;
      do
      {
        v79 = *v76;
        v76 += 4;
        v78 = v79;
        v80 = v79 + 3LL;
        if ( *(_DWORD *)(v11 + 1052) == (unsigned int)(v75 >> 3) )
        {
          v81 = v78 + 65539;
          if ( *(_DWORD *)(v11 + 1048) == 2 )
            v80 = v81;
        }
        v74 += v80;
        v75 += 8LL;
        --v77;
      }
      while ( v77 );
    }
    v82 = v26;
    v83 = v27;
    v84 = v17;
    v85 = sub_1004E02E0(
            (int)__dst,
            (int)v132,
            (int)v28,
            v22,
            v15,
            v17,
            v128[0],
            v20,
            v21,
            v126,
            v27,
            v120 - v27,
            v119,
            v127,
            v26,
            (__int64)&v129,
            (__int64)&v131,
            a6);
    v12 = v85;
    if ( v85 <= 0xFFFFFFFFFFFFFF88LL )
    {
      if ( v85 )
      {
        v86 = v116;
        if ( v85 < v74 + v84 )
        {
          v86 = &v116[v74 + v84];
          v87 = v83 + v85;
          if ( v131 )
            v82 = 0;
          v28 += 4 * v22;
          v88 = v111;
          if ( (_DWORD)v129 )
          {
LABEL_83:
            if ( !v82
              || (unsigned int)(v134 - 1) >= 2
              && (unsigned int)(v136 - 1) >= 2
              && (unsigned int)(v135 - 3) <= 0xFFFFFFFD )
            {
              if ( v86 < &v109[v110] )
              {
                v90 = &v109[v110] - v86;
                v91 = v120 - v87;
                v92 = v87;
                v12 = v90 + 3;
                if ( v90 + 3 > v91 )
                  return -70;
                v94 = a6 + 8 * v90;
                *(_WORD *)v92 = v94;
                *(_BYTE *)(v92 + 2) = BYTE2(v94);
                memcpy((void *)(v92 + 3), v86, v90);
                if ( v12 > 0xFFFFFFFFFFFFFF88LL )
                  return v12;
                v87 = v92 + v12;
                if ( (unsigned __int64)v28 < v118 )
                {
                  v129 = __src[702];
                  v130 = *((_DWORD *)__src + 1406);
                  if ( v13 < v28 )
                  {
                    v95 = *(_DWORD *)(v11 + 1052);
                    v96 = HIDWORD(v129);
                    v97 = v130;
                    v98 = v129;
                    v99 = (unsigned __int64)v13 - *(_QWORD *)(v11 + 976);
                    do
                    {
                      v100 = v13[2];
                      if ( v95 == (unsigned int)(v99 >> 3) && *(_DWORD *)(v11 + 1048) == 1 )
                        v100 |= 0x10000u;
                      v101 = *(_DWORD *)v13;
                      if ( *(_DWORD *)v13 < 4u )
                      {
                        if ( v100 )
                          v103 = *(_DWORD *)v13;
                        else
                          v103 = v101 + 1;
                        v104 = v103 - 1;
                        if ( v103 == 1 )
                          goto LABEL_112;
                        if ( v103 == 4 )
                          v102 = v98 - 1;
                        else
                          v102 = *((_DWORD *)&v129 + v104);
                        if ( v104 == 1 )
                          v96 = v97;
                        HIDWORD(v129) = v98;
                        v130 = v96;
                      }
                      else
                      {
                        HIDWORD(v129) = v98;
                        v130 = v96;
                        v102 = v101 - 3;
                      }
                      v97 = v96;
                      LODWORD(v129) = v102;
                      v96 = v98;
                      v98 = v102;
LABEL_112:
                      v13 += 4;
                      v99 += 8LL;
                    }
                    while ( v13 < v28 );
                  }
                  __dst[702] = v129;
                  *((_DWORD *)__dst + 1406) = v130;
                }
              }
              return v87 - v88;
            }
            return 0;
          }
LABEL_81:
          if ( v127 )
          {
            v89 = v86;
            memcpy(__dst, __src, 0x810u);
            v86 = v89;
          }
          goto LABEL_83;
        }
        v87 = v83;
      }
      else
      {
        v87 = v83;
        v86 = v116;
      }
      v88 = v111;
      goto LABEL_81;
    }
  }
  return v12;
}
