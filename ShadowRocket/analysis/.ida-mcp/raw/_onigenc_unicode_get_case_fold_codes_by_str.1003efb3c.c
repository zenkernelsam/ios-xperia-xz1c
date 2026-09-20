// _onigenc_unicode_get_case_fold_codes_by_str @ 0x1003efb3c
__int64 __fastcall onigenc_unicode_get_case_fold_codes_by_str(
        __int64 a1,
        int a2,
        __int64 a3,
        unsigned __int64 a4,
        _DWORD *a5)
{
  __int64 v10; // x0
  __int64 v11; // x21
  __int64 v12; // x20
  int v14; // w22
  __int64 v15; // x0
  __int64 v16; // x14
  unsigned int v17; // w8
  unsigned __int64 v18; // x27
  __int64 v19; // x23
  int v20; // w28
  __int64 v21; // x0
  unsigned int v22; // w8
  int v23; // w24
  unsigned __int64 v24; // x27
  __int64 v25; // x26
  int v26; // w20
  __int64 v27; // x0
  unsigned int v28; // w8
  int v29; // w0
  int v30; // w25
  unsigned int *v31; // x10
  _DWORD *v32; // x11
  __int64 v33; // x13
  int v34; // t1
  int v35; // w0
  unsigned int *v36; // x10
  _DWORD *v37; // x11
  __int64 v38; // x13
  int v39; // t1
  int v40; // w9
  __int64 v41; // x8
  int v42; // w0
  __int64 v43; // x8
  unsigned int *v44; // x9
  unsigned int v45; // w12
  unsigned int v46; // t1
  _DWORD *v47; // x13
  __int64 v48; // x8
  char *v49; // x9
  __int64 v50; // x8
  int *v51; // x9
  int v52; // w12
  int v53; // t1
  _DWORD *v54; // x13
  __int64 v55; // x25
  int *v56; // x27
  char v57; // w8
  _DWORD *v58; // x0
  char v59; // w26
  int v60; // w0
  __int64 v61; // x28
  __int64 v62; // x8
  __int64 v63; // x9
  __int64 v64; // x10
  int v65; // w14
  __int64 v66; // x15
  int *v67; // x16
  int v68; // w17
  int v69; // t1
  _DWORD *v70; // x0
  __int64 v71; // x27
  _DWORD *v72; // x22
  unsigned int *v73; // x9
  unsigned int *v74; // x21
  int v75; // w0
  __int64 v76; // x28
  __int64 v77; // x8
  __int64 v78; // x9
  __int64 v79; // x11
  __int64 v80; // x12
  __int64 i; // x17
  int v82; // w0
  int v83; // w1
  bool v85; // w2
  __int64 v86; // x3
  _DWORD *v87; // x4
  _DWORD *v88; // x5
  unsigned int *v89; // x9
  __int64 v90; // x8
  unsigned int *v91; // x9
  unsigned int v92; // w13
  unsigned int v93; // t1
  _BOOL4 v95; // w14
  _DWORD *v97; // x14
  char *v98; // x9
  __int64 v99; // x8
  int *v100; // x9
  int v101; // w12
  int v102; // t1
  _DWORD *v103; // x13
  __int64 v104; // x27
  int *v105; // x25
  char v106; // w8
  _DWORD *v107; // x0
  char v108; // w28
  int v109; // w0
  __int64 v110; // x21
  __int64 v111; // x8
  __int64 v112; // x9
  __int64 v113; // x10
  int v114; // w15
  _DWORD *v115; // x16
  __int64 v116; // x17
  int *v117; // x0
  int v118; // t1
  __int64 v119; // x25
  _DWORD *v120; // x21
  int v121; // w0
  __int64 v122; // x24
  __int64 v123; // x8
  __int64 v124; // x9
  __int64 v125; // x12
  __int64 v126; // x13
  __int64 j; // x0
  int v128; // w1
  int v129; // w2
  _DWORD *v130; // x3
  __int64 v131; // x4
  int *v132; // x5
  int v133; // t1
  int v134; // [xsp+4h] [xbp-CCh]
  __int64 v135; // [xsp+8h] [xbp-C8h]
  char *v136; // [xsp+8h] [xbp-C8h]
  char *v137; // [xsp+18h] [xbp-B8h]
  _DWORD v138[3]; // [xsp+24h] [xbp-ACh] BYREF
  _DWORD v139[3]; // [xsp+30h] [xbp-A0h] BYREF
  _DWORD v140[4]; // [xsp+3Ch] [xbp-94h] BYREF
  _DWORD v141[4]; // [xsp+4Ch] [xbp-84h] BYREF
  _BYTE v142[16]; // [xsp+5Ch] [xbp-74h] BYREF
  int v143; // [xsp+6Ch] [xbp-64h] BYREF
  unsigned int v144; // [xsp+70h] [xbp-60h] BYREF
  unsigned int v145; // [xsp+74h] [xbp-5Ch]

  v10 = (*(__int64 (__fastcall **)(__int64, unsigned __int64))(a1 + 32))(a3, a4);
  v11 = v10;
  if ( (a2 & 1) != 0 && (unsigned int)v10 > 0x7F )
    return 0;
  v14 = (*(__int64 (__fastcall **)(__int64))a1)(a3);
  v138[0] = v11;
  v15 = onigenc_unicode_unfold_key(v11);
  v16 = v15;
  if ( v15 )
  {
    v17 = v11;
    if ( *(_WORD *)(v15 + 6) == 1 )
      v17 = OnigUnicodeFolds1[*(__int16 *)(v15 + 4)];
  }
  else
  {
    v17 = v11;
  }
  v135 = v15;
  v139[0] = v17;
  if ( (a2 & 0x40000000) != 0 )
  {
    v18 = a3 + v14;
    if ( v18 < a4 )
    {
      v19 = (*(__int64 (__fastcall **)(__int64, unsigned __int64))(a1 + 32))(a3 + v14, a4);
      v138[1] = v19;
      v20 = (*(__int64 (__fastcall **)(unsigned __int64))a1)(v18);
      v21 = onigenc_unicode_unfold_key(v19);
      if ( v21 )
      {
        v22 = v19;
        if ( *(_WORD *)(v21 + 6) == 1 )
          v22 = OnigUnicodeFolds1[*(__int16 *)(v21 + 4)];
      }
      else
      {
        v22 = v19;
      }
      v23 = v20 + v14;
      v139[1] = v22;
      v24 = v18 + v20;
      if ( v24 < a4 )
      {
        v25 = (*(__int64 (__fastcall **)(unsigned __int64, unsigned __int64))(a1 + 32))(v24, a4);
        v138[2] = v25;
        v26 = (*(__int64 (__fastcall **)(unsigned __int64))a1)(v24);
        v27 = onigenc_unicode_unfold_key(v25);
        if ( v27 )
        {
          v28 = v25;
          if ( *(_WORD *)(v27 + 6) == 1 )
            v28 = OnigUnicodeFolds1[*(__int16 *)(v27 + 4)];
        }
        else
        {
          v28 = v25;
        }
        v139[2] = v28;
        v29 = onigenc_unicode_fold3_key(v139);
        if ( (v29 & 0x80000000) == 0 )
        {
          v30 = v26 + v23;
          v12 = OnigUnicodeFolds3[v29 + 3];
          v134 = v11;
          if ( (int)v12 < 1 )
          {
            v12 = 0;
          }
          else
          {
            v31 = &OnigUnicodeFolds3[v29 + 4];
            v32 = a5 + 2;
            v33 = OnigUnicodeFolds3[v29 + 3];
            do
            {
              *(v32 - 2) = v30;
              *(v32 - 1) = 1;
              v34 = *v31++;
              *v32 = v34;
              v32 += 5;
              --v33;
            }
            while ( v33 );
          }
          v71 = 0;
          v137 = (char *)&OnigUnicodeFolds3[v29];
          v72 = v140;
          v73 = OnigUnicodeFolds1;
          do
          {
            *v72 = *(_DWORD *)&v137[v71];
            *(int *)((char *)&v143 + v71) = 1;
            v74 = v73;
            v75 = onigenc_unicode_fold1_key(v72);
            v73 = v74;
            if ( (v75 & 0x80000000) == 0 )
            {
              v76 = v74[v75 + 1];
              if ( (int)v76 >= 1 )
              {
                memcpy(v72 + 1, &v74[v75 + 2], 4 * v76);
                v73 = v74;
              }
              *(int *)((char *)&v143 + v71) = v76 + 1;
            }
            v71 += 4;
            v72 += 4;
          }
          while ( v71 != 12 );
          v77 = (unsigned int)v143;
          if ( v143 >= 1 )
          {
            v78 = 0;
            v79 = v144;
            v80 = v145;
            do
            {
              if ( (int)v79 >= 1 )
              {
                for ( i = 0; i != v79; ++i )
                {
                  if ( (int)v80 >= 1 )
                  {
                    v82 = v140[v78];
                    v83 = v141[i];
                    v85 = v82 != v134 || v83 != (_DWORD)v19;
                    v86 = v80;
                    v87 = v142;
                    do
                    {
                      if ( v85 || *v87 != (_DWORD)v25 )
                      {
                        v88 = &a5[5 * (int)v12];
                        *v88 = v30;
                        v88[1] = 3;
                        v88[2] = v82;
                        v88[3] = v83;
                        v88[4] = *v87;
                        v12 = (unsigned int)(v12 + 1);
                      }
                      ++v87;
                      --v86;
                    }
                    while ( v86 );
                  }
                }
              }
              ++v78;
            }
            while ( v78 != v77 );
          }
          return v12;
        }
      }
      v35 = onigenc_unicode_fold2_key(v139);
      v16 = v135;
      if ( (v35 & 0x80000000) == 0 )
      {
        v12 = OnigUnicodeFolds2[v35 + 2];
        if ( (int)v12 < 1 )
        {
          v12 = 0;
        }
        else
        {
          v36 = &OnigUnicodeFolds2[v35 + 3];
          v37 = a5 + 2;
          v38 = OnigUnicodeFolds2[v35 + 2];
          do
          {
            *(v37 - 2) = v23;
            *(v37 - 1) = 1;
            v39 = *v36++;
            *v37 = v39;
            v37 += 5;
            --v38;
          }
          while ( v38 );
        }
        v55 = 0;
        v136 = (char *)&OnigUnicodeFolds2[v35];
        v56 = &v143;
        v57 = 1;
        v58 = v140;
        do
        {
          v59 = v57;
          *v58 = *(_DWORD *)&v136[4 * v55];
          *v56 = 1;
          v60 = onigenc_unicode_fold1_key(v58);
          if ( (v60 & 0x80000000) == 0 )
          {
            v61 = OnigUnicodeFolds1[v60 + 1];
            if ( (int)v61 >= 1 )
              memcpy(&v140[4 * v55 + 1], &OnigUnicodeFolds1[v60 + 2], 4 * v61);
            *v56 = v61 + 1;
          }
          v57 = 0;
          v56 = (int *)&v144;
          v58 = v141;
          v55 = 1;
        }
        while ( (v59 & 1) != 0 );
        v62 = (unsigned int)v143;
        if ( v143 >= 1 )
        {
          v63 = 0;
          v64 = v144;
          do
          {
            if ( (int)v64 >= 1 )
            {
              v65 = v140[v63];
              v66 = v64;
              v67 = v141;
              do
              {
                v69 = *v67++;
                v68 = v69;
                if ( v65 != (_DWORD)v11 || v68 != (_DWORD)v19 )
                {
                  v70 = &a5[5 * (int)v12];
                  *v70 = v23;
                  v70[1] = 2;
                  v70[2] = v65;
                  v70[3] = v68;
                  v12 = (unsigned int)(v12 + 1);
                }
                --v66;
              }
              while ( v66 );
            }
            ++v63;
          }
          while ( v63 != v62 );
        }
        return v12;
      }
    }
  }
  if ( v16 )
  {
    v40 = *(unsigned __int16 *)(v16 + 6);
    if ( v40 == 1 )
    {
      v41 = *(__int16 *)(v16 + 4);
      if ( (a2 & 1) != 0 && OnigUnicodeFolds1[v41] > 0x7F )
      {
        v12 = 0;
      }
      else
      {
        v12 = 1;
        *a5 = v14;
        a5[1] = 1;
        a5[2] = OnigUnicodeFolds1[v41];
      }
      v89 = &OnigUnicodeFolds1[v41];
      v90 = v89[1];
      if ( (int)v90 >= 1 )
      {
        v91 = v89 + 2;
        do
        {
          v93 = *v91++;
          v92 = v93;
          v95 = (a2 & 1) == 0 || v92 < 0x80;
          if ( v92 != (_DWORD)v11 && v95 )
          {
            v97 = &a5[5 * (int)v12];
            *v97 = v14;
            v97[1] = 1;
            v97[2] = v92;
            v12 = (unsigned int)(v12 + 1);
          }
          --v90;
        }
        while ( v90 );
      }
      return v12;
    }
    if ( (a2 & 0x40000000) != 0 )
    {
      v48 = *(__int16 *)(v16 + 4);
      if ( v40 == 2 )
      {
        v49 = (char *)&OnigUnicodeFolds2[v48];
        v50 = *((unsigned int *)v49 + 2);
        if ( (int)v50 < 1 )
        {
          v12 = 0;
        }
        else
        {
          v12 = 0;
          v51 = (int *)(v49 + 12);
          do
          {
            v53 = *v51++;
            v52 = v53;
            if ( v53 != (_DWORD)v11 )
            {
              v54 = &a5[5 * (int)v12];
              *v54 = v14;
              v54[1] = 1;
              v54[2] = v52;
              v12 = (unsigned int)(v12 + 1);
            }
            --v50;
          }
          while ( v50 );
        }
        v104 = 0;
        v105 = &v143;
        v106 = 1;
        v107 = v140;
        do
        {
          v108 = v106;
          *v107 = OnigUnicodeFolds2[*(__int16 *)(v16 + 4) + v104];
          *v105 = 1;
          v109 = onigenc_unicode_fold1_key(v107);
          if ( (v109 & 0x80000000) == 0 )
          {
            v110 = OnigUnicodeFolds1[v109 + 1];
            if ( (int)v110 >= 1 )
              memcpy(&v140[4 * v104 + 1], &OnigUnicodeFolds1[v109 + 2], 4 * v110);
            *v105 = v110 + 1;
          }
          v106 = 0;
          v105 = (int *)&v144;
          v107 = v141;
          v104 = 1;
          v16 = v135;
        }
        while ( (v108 & 1) != 0 );
        v111 = (unsigned int)v143;
        if ( v143 >= 1 )
        {
          v112 = 0;
          v113 = v144;
          do
          {
            if ( (int)v113 >= 1 )
            {
              v114 = v140[v112];
              v115 = &a5[5 * (int)v12 + 2];
              v12 = (unsigned int)(v113 + v12);
              v116 = v113;
              v117 = v141;
              do
              {
                *(v115 - 2) = v14;
                *(v115 - 1) = 2;
                v118 = *v117++;
                *v115 = v114;
                v115[1] = v118;
                v115 += 5;
                --v116;
              }
              while ( v116 );
            }
            ++v112;
          }
          while ( v112 != v111 );
        }
      }
      else
      {
        v98 = (char *)&OnigUnicodeFolds3[v48];
        v99 = *((unsigned int *)v98 + 3);
        if ( (int)v99 < 1 )
        {
          v12 = 0;
        }
        else
        {
          v12 = 0;
          v100 = (int *)(v98 + 16);
          do
          {
            v102 = *v100++;
            v101 = v102;
            if ( v102 != (_DWORD)v11 )
            {
              v103 = &a5[5 * (int)v12];
              *v103 = v14;
              v103[1] = 1;
              v103[2] = v101;
              v12 = (unsigned int)(v12 + 1);
            }
            --v99;
          }
          while ( v99 );
        }
        v119 = 0;
        v120 = v140;
        do
        {
          *v120 = OnigUnicodeFolds3[*(__int16 *)(v16 + 4) + v119];
          *(int *)((char *)&v143 + v119 * 4) = 1;
          v121 = onigenc_unicode_fold1_key(v120);
          if ( (v121 & 0x80000000) == 0 )
          {
            v122 = OnigUnicodeFolds1[v121 + 1];
            if ( (int)v122 >= 1 )
              memcpy(v120 + 1, &OnigUnicodeFolds1[v121 + 2], 4 * v122);
            *(int *)((char *)&v143 + v119 * 4) = v122 + 1;
          }
          ++v119;
          v120 += 4;
          v16 = v135;
        }
        while ( v119 != 3 );
        v123 = (unsigned int)v143;
        if ( v143 >= 1 )
        {
          v124 = 0;
          v125 = v144;
          v126 = v145;
          do
          {
            if ( (int)v125 >= 1 )
            {
              for ( j = 0; j != v125; ++j )
              {
                if ( (int)v126 >= 1 )
                {
                  v128 = v140[v124];
                  v129 = v141[j];
                  v130 = &a5[5 * (int)v12 + 2];
                  v12 = (unsigned int)(v126 + v12);
                  v131 = v126;
                  v132 = (int *)v142;
                  do
                  {
                    *(v130 - 2) = v14;
                    *(v130 - 1) = 3;
                    *v130 = v128;
                    v130[1] = v129;
                    v133 = *v132++;
                    v130[2] = v133;
                    v130 += 5;
                    --v131;
                  }
                  while ( v131 );
                }
              }
            }
            ++v124;
          }
          while ( v124 != v123 );
        }
      }
      return v12;
    }
    return 0;
  }
  v42 = onigenc_unicode_fold1_key(v138);
  if ( v42 < 0 )
    return 0;
  v43 = OnigUnicodeFolds1[v42 + 1];
  if ( (int)v43 < 1 )
    return 0;
  v12 = 0;
  v44 = &OnigUnicodeFolds1[v42 + 2];
  do
  {
    v46 = *v44++;
    v45 = v46;
    if ( (a2 & 1) == 0 || v45 <= 0x7F )
    {
      v47 = &a5[5 * (int)v12];
      *v47 = v14;
      v47[1] = 1;
      v47[2] = v45;
      v12 = (unsigned int)(v12 + 1);
    }
    --v43;
  }
  while ( v43 );
  return v12;
}
