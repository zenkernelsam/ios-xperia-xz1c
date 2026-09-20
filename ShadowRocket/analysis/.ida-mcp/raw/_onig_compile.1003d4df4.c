// _onig_compile @ 0x1003d4df4
__int64 __fastcall onig_compile(__int64 a1, __int64 a2, __int64 a3, _QWORD *a4)
{
  __int64 v8; // x22
  int v9; // w9
  int v10; // w10
  int v11; // w8
  __int64 v12; // x11
  void *v13; // x0
  void *v14; // x0
  void *v15; // x0
  __int64 v16; // x21
  __int64 v17; // x8
  __int64 v18; // x0
  __int64 v19; // x9
  char v20; // w9
  __int16 v21; // w8
  int v22; // w10
  int v23; // w9
  __int64 v24; // x22
  int v25; // w23
  __int128 v26; // q1
  __int128 v27; // q1
  __int128 v28; // q0
  __int128 v29; // q1
  __int128 v30; // q3
  __int128 v31; // q0
  __int128 v32; // q0
  __int128 v33; // q1
  __int128 v34; // q4
  __int128 v35; // q0
  __int128 v36; // q1
  __int128 v37; // q2
  int v38; // s0
  int v39; // w9
  __int64 v40; // x8
  __int64 v41; // x10
  char v42; // w9
  char *v43; // x0
  char *v44; // x24
  int v45; // w0
  int v46; // w22
  int v47; // w8
  unsigned __int8 *v48; // x23
  unsigned __int64 v49; // x25
  __int64 v50; // x26
  unsigned int v51; // w8
  unsigned __int64 v52; // x24
  int v53; // w0
  signed int v54; // w9
  int8x16_t v55; // q0
  __int64 v56; // x27
  unsigned int v57; // w0
  unsigned int v58; // w9
  __int64 v59; // x8
  __int64 v60; // x11
  unsigned __int8 *v61; // x9
  __int64 v62; // x10
  unsigned int v63; // t1
  int v64; // s0
  __int64 v65; // x0
  __int64 v67; // x0
  __int64 v68; // x8
  __int64 v69; // x9
  int v70; // w8
  __int64 v71; // x8
  bool v72; // cc
  __int64 v73; // [xsp+8h] [xbp-358h] BYREF
  void *v74; // [xsp+10h] [xbp-350h]
  _BYTE v75[24]; // [xsp+18h] [xbp-348h] BYREF
  int v76; // [xsp+30h] [xbp-330h]
  int v77; // [xsp+34h] [xbp-32Ch]
  int v78; // [xsp+38h] [xbp-328h]
  __int64 v79; // [xsp+50h] [xbp-310h]
  __int64 v80; // [xsp+58h] [xbp-308h]
  int v81; // [xsp+68h] [xbp-2F8h]
  void *v82; // [xsp+F8h] [xbp-268h]
  int v83; // [xsp+104h] [xbp-25Ch]
  __int64 v84; // [xsp+128h] [xbp-238h] BYREF
  _QWORD v85[2]; // [xsp+130h] [xbp-230h] BYREF
  int v86; // [xsp+140h] [xbp-220h]
  _BYTE *v87; // [xsp+148h] [xbp-218h]
  __int64 v88; // [xsp+150h] [xbp-210h] BYREF
  int v89; // [xsp+158h] [xbp-208h]
  int v90; // [xsp+15Ch] [xbp-204h]
  _QWORD v91[2]; // [xsp+160h] [xbp-200h] BYREF
  int v92; // [xsp+174h] [xbp-1ECh]
  __int64 v93; // [xsp+178h] [xbp-1E8h] BYREF
  _DWORD v94[24]; // [xsp+190h] [xbp-1D0h] BYREF
  __int64 v95; // [xsp+1F0h] [xbp-170h] BYREF
  int v96; // [xsp+200h] [xbp-160h]
  __int128 v97; // [xsp+204h] [xbp-15Ch]
  __int128 v98; // [xsp+214h] [xbp-14Ch]
  __int128 v99; // [xsp+224h] [xbp-13Ch]
  __int128 v100; // [xsp+234h] [xbp-12Ch]
  __int128 v101; // [xsp+244h] [xbp-11Ch]
  __int128 v102; // [xsp+254h] [xbp-10Ch]
  __int128 v103; // [xsp+264h] [xbp-FCh]
  __int128 v104; // [xsp+274h] [xbp-ECh]
  __int128 v105; // [xsp+284h] [xbp-DCh]
  __int128 v106; // [xsp+294h] [xbp-CCh]
  __int128 v107; // [xsp+2A4h] [xbp-BCh]
  __int128 v108; // [xsp+2B4h] [xbp-ACh]
  __int128 v109; // [xsp+2C4h] [xbp-9Ch]
  __int128 v110; // [xsp+2D4h] [xbp-8Ch]
  __int128 v111; // [xsp+2E4h] [xbp-7Ch]
  __int128 v112; // [xsp+2F4h] [xbp-6Ch]

  v73 = 0;
  v74 = 0;
  if ( *(_DWORD *)(a1 + 28) )
  {
LABEL_2:
    *(_DWORD *)(a1 + 24) = 0;
    v8 = sub_1003D54A0(a1, a2, a3, v75, &v84, a4, &v73);
    if ( (_DWORD)v8 )
      return v8;
    v9 = v76;
    v10 = v77;
    v11 = v77 | v76;
    *(_DWORD *)(a1 + 64) = v76;
    *(_DWORD *)(a1 + 68) = v11;
    v12 = *(_QWORD *)(a1 + 448);
    if ( !v12 || !*(_DWORD *)(v12 + 24) )
    {
      if ( (v11 & 1) != 0 )
        v11 = v78 | v9;
      else
        v11 = v78 & v10 | v9;
    }
    *(_DWORD *)(a1 + 72) = v11;
    *(_QWORD *)(a1 + 168) = 0;
    *(_DWORD *)(a1 + 432) = 0;
    *(_QWORD *)(a1 + 144) = 0;
    *(_QWORD *)(a1 + 152) = 0;
    *(_QWORD *)(a1 + 136) = 0;
    v15 = *(void **)(a1 + 160);
    if ( v15 )
    {
      free(v15);
      *(_QWORD *)(a1 + 160) = 0;
    }
    v16 = v84;
    v17 = *(_QWORD *)(a1 + 96);
    v85[0] = 0;
    v85[1] = v17;
    v86 = *(_DWORD *)(a1 + 120);
    v87 = v75;
    v18 = sub_1003DAAD8(v84, &v88, v85);
    if ( (_DWORD)v18 )
    {
      v8 = v18;
LABEL_18:
      if ( v81 >= 1 && v74 )
        free(v74);
      goto LABEL_21;
    }
    v20 = v89;
    v21 = v90;
    if ( (v89 & 6) != 0 )
      v22 = 16468;
    else
      v22 = 49236;
    *(_DWORD *)(a1 + 144) = v22 & v89 | v90 & 0x182;
    if ( (v21 & 0x180) != 0 )
      *(_QWORD *)(a1 + 148) = v88;
    if ( v92 <= 0 && v94[5] < 1 )
    {
      if ( v96 < 1 )
      {
        v23 = *(_DWORD *)(a1 + 156) | v20 & 0x20;
        *(_DWORD *)(a1 + 156) = v23;
        if ( !HIDWORD(v88) )
          *(_DWORD *)(a1 + 156) = v23 | v21 & 0x200;
        goto LABEL_73;
      }
      goto LABEL_38;
    }
    v24 = *(_QWORD *)(a1 + 96);
    sub_1003DB4E4(v24, v91, v94);
    if ( v96 < 1 )
    {
      v25 = v92;
    }
    else
    {
      v25 = v92;
      if ( (int)sub_1003DBCD4(v91, &v95, (unsigned int)(60 * v92), 0xC8u / v96) > 0 )
      {
LABEL_38:
        v26 = v98;
        *(_OWORD *)(a1 + 176) = v97;
        *(_OWORD *)(a1 + 192) = v26;
        v27 = v100;
        *(_OWORD *)(a1 + 208) = v99;
        *(_OWORD *)(a1 + 224) = v27;
        v28 = v110;
        v29 = v111;
        v30 = v108;
        *(_OWORD *)(a1 + 368) = v109;
        *(_OWORD *)(a1 + 384) = v28;
        v31 = v112;
        *(_OWORD *)(a1 + 400) = v29;
        *(_OWORD *)(a1 + 416) = v31;
        v32 = v106;
        v33 = v107;
        v34 = v104;
        *(_OWORD *)(a1 + 304) = v105;
        *(_OWORD *)(a1 + 320) = v32;
        v35 = v101;
        *(_OWORD *)(a1 + 336) = v33;
        *(_OWORD *)(a1 + 352) = v30;
        v36 = v102;
        v37 = v103;
        *(_OWORD *)(a1 + 240) = v35;
        *(_OWORD *)(a1 + 256) = v36;
        *(_OWORD *)(a1 + 272) = v37;
        *(_OWORD *)(a1 + 288) = v34;
        v38 = v95;
        *(_QWORD *)(a1 + 436) = v95;
        *(_DWORD *)(a1 + 136) = 4;
        if ( v38 != -1 )
        {
          v39 = *(_DWORD *)(*(_QWORD *)(a1 + 96) + 20LL) + v38;
          v40 = 172;
          v41 = 168;
LABEL_40:
          v8 = 0;
          *(_DWORD *)(a1 + 140) = v39;
          v42 = 1;
          goto LABEL_72;
        }
        v8 = 0;
        v42 = 1;
        v40 = 172;
        v41 = 168;
LABEL_72:
        *(_DWORD *)(a1 + 156) |= *(_DWORD *)((_BYTE *)&v88 + v41) & 0x20 | *(_DWORD *)((_BYTE *)&v88 + v40) & 0x200;
        if ( (v42 & 1) == 0 )
          goto LABEL_18;
LABEL_73:
        if ( v82 )
        {
          free(v82);
          v82 = 0;
        }
        v65 = sub_1003D5718(v16, a1, v75);
        if ( (_DWORD)v65 )
        {
          v8 = v65;
          if ( v81 >= 1 && v74 )
            free(v74);
          goto LABEL_79;
        }
        if ( v83 >= 1 )
        {
          v67 = sub_1003D699C(a1, 79);
          if ( (_DWORD)v67 )
            goto LABEL_85;
          *(_DWORD *)(*(_QWORD *)(a1 + 16) + 8LL) = 0;
          *(_DWORD *)(*(_QWORD *)(a1 + 16) + 12LL) = 0;
          *(_DWORD *)(*(_QWORD *)(a1 + 16) + 16LL) = 0;
        }
        v67 = sub_1003D699C(a1, 1);
        if ( !(_DWORD)v67 )
        {
          if ( v81 >= 1 )
          {
            v8 = sub_1003D6A20(&v73, a1);
            if ( v74 )
              free(v74);
            if ( (_DWORD)v8 )
              goto LABEL_21;
          }
          v67 = sub_1003D6A80(a1, *(unsigned int *)(a1 + 24));
          if ( !(_DWORD)v67 )
          {
            if ( *(int *)(a1 + 52) >= 1 )
            {
              v68 = 0;
              v69 = 8;
              do
              {
                *(_QWORD *)(*(_QWORD *)(a1 + 88) + v69) = *(_QWORD *)a1 + 24LL * *(int *)(*(_QWORD *)(a1 + 88) + v69);
                ++v68;
                v69 += 16;
              }
              while ( v68 < *(int *)(a1 + 52) );
            }
            if ( *(_DWORD *)(a1 + 72) )
              goto LABEL_95;
            v71 = *(_QWORD *)(a1 + 448);
            if ( v71 )
            {
              if ( *(_DWORD *)(v71 + 24) )
                v72 = 0;
              else
                v72 = v81 <= 0;
              if ( !v72 )
                goto LABEL_95;
            }
            else if ( v81 >= 1 )
            {
LABEL_95:
              v70 = 2;
              goto LABEL_96;
            }
            if ( !*(_DWORD *)(a1 + 68) )
            {
              *(_DWORD *)(a1 + 76) = 0;
LABEL_97:
              v8 = sub_1003D6B2C(a1);
              if ( !(_DWORD)v8 )
              {
LABEL_79:
                onig_node_free(v16);
                onig_init_for_match_at(a1);
                return v8;
              }
LABEL_21:
              if ( a4 && v79 )
              {
                v19 = v80;
                a4[1] = v79;
                a4[2] = v19;
              }
              onig_node_free(v16);
              if ( v82 )
                free(v82);
              return v8;
            }
            v70 = 1;
LABEL_96:
            *(_DWORD *)(a1 + 76) = v70;
            goto LABEL_97;
          }
        }
LABEL_85:
        v8 = v67;
        goto LABEL_21;
      }
    }
    if ( v25 )
    {
      v43 = (char *)malloc(v25);
      *(_QWORD *)(a1 + 160) = v43;
      if ( !v43 )
      {
        v42 = 0;
        v8 = 4294967291LL;
        goto LABEL_71;
      }
      v44 = v43;
      memcpy(v43, &v93, v25);
      *(_QWORD *)(a1 + 168) = &v44[v25];
      v45 = (*(__int64 (__fastcall **)(char *))(v24 + 112))(v44);
      v46 = v45;
      if ( v92 > 1 || (v47 = 1, v92 == 1) && v45 )
      {
        v48 = *(unsigned __int8 **)(a1 + 160);
        v49 = *(_QWORD *)(a1 + 168);
        v50 = *(_QWORD *)(a1 + 96);
        v51 = (*(_DWORD *)(v50 + 144) >> 2) & 7;
        if ( v51 == 7 )
        {
          v52 = *(_QWORD *)(a1 + 160);
          do
          {
            v53 = (*(__int64 (__fastcall **)(unsigned __int64))v50)(v52);
            v52 += v53;
          }
          while ( v52 < v49 );
          v51 = v53 == 1;
        }
        v54 = v51 + v49 - (_DWORD)v48;
        if ( v54 > 254 )
        {
          v42 = 0;
          v8 = 4294967285LL;
LABEL_71:
          v40 = 28;
          v41 = 24;
          goto LABEL_72;
        }
        v55 = vdupq_n_s8(v54);
        *(_DWORD *)(a1 + 432) = v51;
        *(int8x16_t *)(a1 + 176) = v55;
        *(int8x16_t *)(a1 + 192) = v55;
        *(int8x16_t *)(a1 + 208) = v55;
        *(int8x16_t *)(a1 + 224) = v55;
        *(int8x16_t *)(a1 + 240) = v55;
        *(int8x16_t *)(a1 + 256) = v55;
        *(int8x16_t *)(a1 + 272) = v55;
        *(int8x16_t *)(a1 + 288) = v55;
        *(int8x16_t *)(a1 + 304) = v55;
        *(int8x16_t *)(a1 + 320) = v55;
        *(int8x16_t *)(a1 + 336) = v55;
        *(int8x16_t *)(a1 + 352) = v55;
        *(int8x16_t *)(a1 + 368) = v55;
        *(int8x16_t *)(a1 + 384) = v55;
        *(int8x16_t *)(a1 + 400) = v55;
        *(int8x16_t *)(a1 + 416) = v55;
        if ( (unsigned __int64)v48 < v49 )
        {
          v56 = v51 - 1LL;
          do
          {
            v57 = (*(__int64 (__fastcall **)(unsigned __int8 *))v50)(v48);
            v58 = v49 - (_DWORD)v48;
            if ( (unsigned __int64)&v48[v57] <= v49 )
              v59 = v57;
            else
              v59 = v58;
            if ( (int)v59 >= 1 )
            {
              v60 = v56 + (int)v58;
              v61 = v48;
              v62 = v59;
              do
              {
                if ( v60 < 1 )
                  break;
                v63 = *v61++;
                *(_BYTE *)(a1 + 176 + v63) = v60--;
                --v62;
              }
              while ( v62 );
            }
            v48 += (int)v59;
          }
          while ( (unsigned __int64)v48 < v49 );
        }
        if ( v46 )
          v47 = 2;
        else
          v47 = 3;
      }
      *(_DWORD *)(a1 + 136) = v47;
      v64 = v91[0];
      *(_QWORD *)(a1 + 436) = v91[0];
      if ( v64 != -1 )
      {
        v39 = v64 + *(_DWORD *)(a1 + 168) - *(_DWORD *)(a1 + 160);
        v40 = 28;
        v41 = 24;
        goto LABEL_40;
      }
    }
    v8 = 0;
    v42 = 1;
    goto LABEL_71;
  }
  v13 = realloc(*(void **)a1, 0xC0u);
  if ( v13 )
  {
    *(_QWORD *)a1 = v13;
    v14 = realloc(*(void **)(a1 + 8), 0x20u);
    if ( v14 )
    {
      *(_QWORD *)(a1 + 8) = v14;
      *(_QWORD *)(a1 + 16) = 0;
      *(_DWORD *)(a1 + 28) = 8;
      goto LABEL_2;
    }
  }
  if ( a4 )
  {
    *a4 = *(_QWORD *)(a1 + 96);
    a4[1] = 0;
  }
  return 4294967291LL;
}
