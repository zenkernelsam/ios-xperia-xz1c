// _wa_sudoku_table_new @ 0x1004bd6c0
_QWORD *__fastcall wa_sudoku_table_new(
        const char *a1,
        __int64 a2,
        _BYTE *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        int32x2_t a16,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12,
        __int64 a13,
        int a14,
        char a15,
        __int64 a17)
{
  _QWORD *v20; // x0
  __int64 v21; // x19
  int v22; // w0
  __int64 v23; // x8
  int8x16_t v24; // q2
  int8x16_t v25; // q3
  char v26; // w8
  _BYTE *v27; // x9
  __int64 v28; // x10
  unsigned __int64 *v29; // x0
  __int64 v30; // x8
  __int64 v31; // x8
  _BYTE *v32; // x9
  _OWORD *v33; // x0
  _OWORD *v34; // x20
  CC_LONG v35; // w0
  __int64 v36; // x8
  unsigned __int64 v37; // x9
  unsigned __int64 v38; // x14
  unsigned int i; // w10
  int v40; // w15
  unsigned int v41; // w15
  __int64 v42; // x15
  int32x2_t v43; // d0
  unsigned __int64 v44; // x9
  int8x8_t v45; // d1
  int8x8_t v46; // d2
  unsigned __int64 v47; // x10
  unsigned __int64 v48; // x10
  int8x8_t v49; // d2
  unsigned __int64 v50; // x10
  __int128 v51; // q2
  __int64 v52; // x10
  unsigned int v54; // w8
  int v55; // w9
  unsigned int v56; // w11
  unsigned int v57; // w12
  unsigned int v58; // w13
  unsigned int v59; // w14
  unsigned int v60; // w15
  unsigned int *v61; // x16
  unsigned int v62; // w17
  _BYTE *v64; // x0
  _BYTE *v65; // x21
  unsigned __int64 v66; // x8
  _BYTE *v67; // x9
  __int64 v68; // x13
  __int64 v69; // x14
  int v70; // w16
  int v71; // w17
  __int64 j; // x13
  __int64 v73; // x16
  int v74; // w0
  int v75; // w1
  __int64 v76; // x14
  _QWORD *v77; // x13
  unsigned __int64 v78; // x24
  char *v79; // x15
  _BYTE *v80; // x21
  char *v81; // x22
  __int64 k; // x8
  __int64 v83; // x10
  __int64 v84; // x8
  unsigned int v85; // w8
  unsigned int v86; // w10
  unsigned int v87; // w12
  unsigned int v88; // w9
  unsigned int v89; // w16
  unsigned int v90; // w11
  unsigned int v91; // w28
  unsigned int v92; // w19
  unsigned __int64 v93; // x8
  __int64 v94; // x9
  __int64 v95; // x1
  int v96; // w0
  int v97; // w9
  __int64 v98; // x10
  _QWORD *v99; // x19
  void *v101; // x19
  void *v102; // [xsp+0h] [xbp-87B0h]
  char *v103; // [xsp+8h] [xbp-87A8h]
  __int64 v104; // [xsp+10h] [xbp-87A0h]
  unsigned int v105; // [xsp+18h] [xbp-8798h]
  unsigned int v106; // [xsp+1Ch] [xbp-8794h]
  _QWORD *v107; // [xsp+20h] [xbp-8790h]
  _DWORD v108[2]; // [xsp+28h] [xbp-8788h]
  _QWORD v109[608]; // [xsp+30h] [xbp-8780h] BYREF
  __int64 v110; // [xsp+1330h] [xbp-7480h] BYREF
  int v111; // [xsp+133Ch] [xbp-7474h] BYREF
  _BYTE v112[536]; // [xsp+1340h] [xbp-7470h] BYREF
  _QWORD v113[2]; // [xsp+1558h] [xbp-7258h] BYREF
  unsigned __int8 v114[32]; // [xsp+1568h] [xbp-7248h] BYREF
  _BYTE v115[29120]; // [xsp+1588h] [xbp-7228h] BYREF

  v20 = calloc(1u, 0x54F8u);
  v21 = (__int64)v20;
  v111 = 0;
  v110 = 0;
  if ( !a1 || !v20 )
    goto LABEL_116;
  v20[2566] = 1;
  v22 = sub_1004BE034(a2);
  if ( v22 < 0 )
    goto LABEL_15;
  v107 = (_QWORD *)v21;
  if ( v22 )
  {
    bzero((void *)(v21 + 20539), 0x495u);
    v23 = 0;
    qmemcpy((void *)(v21 + 20536), "@@? !\"#$%&'()*+,-./0123456789:;<=>?", 35);
    *(_QWORD *)(v21 + 20800) = 32;
    *(_BYTE *)(v21 + 20808) = 1;
    qmemcpy((void *)(v21 + 21129), "@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~\n", 64);
    v24.i64[0] = 0xA0A0A0A0A0A0A0ALL;
    v24.i64[1] = 0xA0A0A0A0A0A0A0ALL;
    do
    {
      v25 = vdupq_n_s8(16 * (int)v23);
      *(int8x16_t *)(v21 + 20809 + 16 * v23++) = vbslq_s8(
                                                   vceqq_s8(v25, (int8x16_t)xmmword_100672380),
                                                   v24,
                                                   vorrq_s8(v25, (int8x16_t)xmmword_100672340));
    }
    while ( v23 != 4 );
    v26 = 0;
    v27 = (_BYTE *)(v21 + 20873);
    v28 = 256;
    do
    {
      if ( (v26 & 0x40) != 0 )
      {
        *v27 = 1;
        v27[320] = v26 & 0x3F;
        v27[576] = 1;
      }
      ++v26;
      ++v27;
      --v28;
    }
    while ( v28 );
    *(_BYTE *)(v21 + 20883) = 1;
    *(_BYTE *)(v21 + 21203) = 63;
    *(_BYTE *)(v21 + 21459) = 1;
    goto LABEL_22;
  }
  if ( !a3 || !*a3 )
  {
    bzero((void *)(v21 + 20539), 0x495u);
    v30 = 0;
    *(_WORD *)(v21 + 20536) = 144;
    *(_BYTE *)(v21 + 20538) = 0x80;
    *(_QWORD *)(v21 + 20800) = 16;
    qmemcpy((void *)(v21 + 21145), " !\"#$%&'()*+,-./@ABCDEFGHIJKLMNO`abcdefghijklmno", 48);
    *(_OWORD *)(v21 + 21129) = xmmword_100560010;
    *(_OWORD *)(v21 + 20539) = xmmword_100672390;
    do
    {
      *(int8x16_t *)(v21 + 20809 + 16 * v30) = vorrq_s8(vdupq_n_s8(32 * (int)v30), (int8x16_t)xmmword_100560010);
      ++v30;
    }
    while ( v30 != 4 );
    v31 = 0;
    v32 = (_BYTE *)(v21 + 20873);
    do
    {
      if ( (v31 & 0x90) == 0 )
      {
        *v32 = 1;
        v32[320] = v31 & 0xF | (16 * (((unsigned int)v31 >> 5) & 3));
        v32[576] = 1;
      }
      ++v31;
      ++v32;
    }
    while ( v31 != 256 );
    goto LABEL_22;
  }
  if ( !(unsigned int)sub_1004BE1E0(v21 + 20536, a3) )
  {
LABEL_15:
    v29 = (unsigned __int64 *)v21;
LABEL_121:
    wa_sudoku_table_free(v29);
    return 0;
  }
LABEL_22:
  if ( (unsigned int)sub_1004BE56C(a1, a2, a3, v21 + 21712) )
  {
    *(_BYTE *)(v21 + 21744) = 1;
    v33 = malloc(0x1200u);
    if ( v33 )
    {
      v34 = v33;
      v113[1] = 0;
      v113[0] = 0;
      sub_1004BE778(v113, 0, v33, &v111);
      if ( v111 != 288 )
        goto LABEL_117;
      v35 = strlen(a1);
      CC_SHA256(a1, v35, v114);
      v36 = 0;
      v37 = v110;
      do
        v37 = v114[v36++] | (v37 << 8);
      while ( v36 != 8 );
      v110 = v37;
      sodium_memzero((__int64)v114, 0x20u);
      LODWORD(v38) = v110 % 0x7FFFFFFF + (v110 % 0x7FFFFFFF < 0 ? 0x7FFFFFFFuLL : 0)
                   ? v110 % 0x7FFFFFFF + (v110 % 0x7FFFFFFF < 0 ? 0x7FFFFFFF : 0)
                   : 89482311;
      for ( i = -20; i != 607; ++i )
      {
        LODWORD(v38) = (((unsigned int)v38 / 0xADC8) | (((unsigned int)v38 / 0xADC8) << 31)) + 48271 * v38;
        if ( (v38 & 0x80000000) == 0LL )
          v38 = (unsigned int)v38;
        else
          v38 = (unsigned int)(v38 + 0x7FFFFFFF);
        if ( (i & 0x80000000) == 0 )
        {
          v40 = (((unsigned int)v38 / 0xADC8) | (((unsigned int)v38 / 0xADC8) << 31)) + 48271 * v38;
          v41 = v40 + (v40 < 0 ? 0x7FFFFFFF : 0);
          v38 = ((unsigned __int64)v41 << 20) ^ (v38 << 40);
          LODWORD(v42) = ((v41 / 0xADC8) | ((v41 / 0xADC8) << 31)) + 48271 * v41;
          if ( (int)v42 >= 0 )
            v42 = (unsigned int)v42;
          else
            v42 = (unsigned int)(v42 + 0x7FFFFFFF);
          v109[i + 1] = v38 ^ qword_100672440[i] ^ v42;
          LODWORD(v38) = v42;
        }
      }
      v43 = (int32x2_t)0x14E00000000LL;
      v44 = 288;
      v45 = (int8x8_t)vdup_n_s32(0x25Eu);
      do
      {
        v46 = (int8x8_t)vclez_s32(v43);
        v43 = vadd_s32((int32x2_t)vorn_s8(vand_s8(v46, v45), v46), v43);
        v47 = v109[v43.i32[1] + 1] + v109[v43.i32[0] + 1];
        v109[v43.i32[1] + 1] = v47;
        v48 = (unsigned int)(v47 >> 31) * v44;
        if ( v44 > (unsigned int)v48 )
        {
          while ( -(int)v44 % (unsigned int)v44 > (unsigned int)v48 )
          {
            v49 = (int8x8_t)vclez_s32(v43);
            v43 = vadd_s32((int32x2_t)vorn_s8(vand_s8(v49, v45), v49), v43);
            v50 = v109[v43.i32[1] + 1] + v109[v43.i32[0] + 1];
            v109[v43.i32[1] + 1] = v50;
            v48 = (unsigned int)(v50 >> 31) * v44;
          }
        }
        v51 = v34[v44 - 1];
        v52 = (v48 >> 28) & 0xFFFFFFFF0LL;
        v34[v44 - 1] = *(_OWORD *)((char *)v34 + v52);
        *(_OWORD *)((char *)v34 + v52) = v51;
      }
      while ( (__int64)v44-- > 2 );
      v54 = 0;
      v55 = 0;
      v109[0] = v43;
      do
      {
        v56 = v54++;
        v57 = v54;
        do
        {
          v58 = v57++;
          v59 = v57;
          if ( v58 <= 0xD )
          {
            do
            {
              v60 = v59++;
              v61 = (unsigned int *)&v115[16 * v55 + 8];
              v62 = v59;
              do
              {
                *(v61 - 2) = v56;
                *(v61 - 1) = v58;
                *v61 = v60;
                v61[1] = v62;
                v61 += 4;
                ++v55;
              }
              while ( v62++ < 0xF );
            }
            while ( v60 <= 0xD );
          }
        }
        while ( v57 != 14 );
      }
      while ( v54 != 13 );
      v64 = calloc(0x100u, 0xE4u);
      if ( v64 )
      {
        v65 = v64;
        v66 = 0;
        v67 = v115;
        do
        {
          v68 = 0;
          memset(v112, 0, 512);
          do
          {
            v69 = 0;
            v70 = 0;
            do
            {
              v71 = (*((_BYTE *)&v34[v68] + *(int *)&v67[v69]) - 1) & 3 | (4 * v70);
              v69 += 4;
              v70 = v71;
            }
            while ( v69 != 16 );
            ++*(_WORD *)&v112[2 * (unsigned __int8)v71];
            ++v68;
          }
          while ( v68 != 288 );
          for ( j = 0; j != 256; ++j )
          {
            v73 = 0;
            v74 = 0;
            do
            {
              v75 = (*((_BYTE *)&v34[j] + *(int *)&v67[v73]) - 1) & 3 | (4 * v74);
              v73 += 4;
              v74 = v75;
            }
            while ( v73 != 16 );
            if ( *(_WORD *)&v112[2 * (unsigned __int8)v75] == 1 )
              v65[228 * j + (v66 >> 3)] |= 1 << (v66 & 7);
          }
          ++v66;
          v67 += 16;
        }
        while ( v66 != 1820 );
        v76 = 0;
        v77 = (_QWORD *)v21;
        v102 = v65;
        while ( 2 )
        {
          v78 = 0;
          v79 = &v65[228 * v76];
          v80 = v115;
          v81 = (char *)&v34[v76];
          v103 = v79;
          v104 = v76;
          do
          {
            if ( (((unsigned __int8)v79[v78 >> 3] >> (v78 & 7)) & 1) != 0 )
            {
              for ( k = 0; k != 4; ++k )
              {
                v83 = (unsigned __int8)*(_DWORD *)&v80[4 * k];
                *((_BYTE *)&v108[1] + k) = *(_DWORD *)&v80[4 * k];
                v112[k] = v81[v83];
              }
              v84 = 0;
              v108[0] = 0;
              do
              {
                *((_BYTE *)v108 + v84) = *((_BYTE *)&v107[2 * (unsigned __int8)v112[v84] + 2599]
                                         + *((unsigned __int8 *)&v108[1] + v84)
                                         + 1);
                ++v84;
              }
              while ( v84 != 4 );
              v85 = LOBYTE(v108[0]);
              v86 = BYTE2(v108[0]);
              if ( LOBYTE(v108[0]) >= (unsigned int)BYTE1(v108[0]) )
                v87 = BYTE1(v108[0]);
              else
                v87 = LOBYTE(v108[0]);
              if ( LOBYTE(v108[0]) <= (unsigned int)BYTE1(v108[0]) )
                v85 = BYTE1(v108[0]);
              if ( BYTE2(v108[0]) >= (unsigned int)HIBYTE(v108[0]) )
                v88 = HIBYTE(v108[0]);
              else
                v88 = BYTE2(v108[0]);
              if ( BYTE2(v108[0]) <= (unsigned int)HIBYTE(v108[0]) )
                v86 = HIBYTE(v108[0]);
              if ( v87 >= v88 )
                v89 = v88;
              else
                v89 = v87;
              if ( v87 > v88 )
                v88 = v87;
              if ( v85 >= v86 )
                v90 = v86;
              else
                v90 = v85;
              if ( v85 > v86 )
                v86 = v85;
              if ( v90 >= v88 )
                v91 = v88;
              else
                v91 = v90;
              if ( v90 <= v88 )
                v92 = v88;
              else
                v92 = v90;
              v93 = v77[515];
              if ( v93 >> 10 > 0x1C6 )
              {
LABEL_118:
                v101 = v102;
                sodium_memzero((__int64)v102, 0xE400u);
                goto LABEL_119;
              }
              if ( v93 == v77[516] )
              {
                v94 = 2 * v93;
                v105 = v86;
                v106 = v89;
                if ( 2 * v93 >= 0x71C00 )
                  v94 = 465920;
                if ( v93 )
                  v95 = v94;
                else
                  v95 = 4096;
                v96 = sub_1004BFB8C(v77, v95);
                v86 = v105;
                v89 = v106;
                v79 = v103;
                v76 = v104;
                v77 = v107;
                if ( !v96 )
                  goto LABEL_118;
                v93 = v107[515];
              }
              v97 = (v89 << 24) | (v91 << 16) | (v92 << 8) | v86;
              v98 = v77[514] + 5 * v93;
              *(_DWORD *)v98 = v97;
              *(_BYTE *)(v98 + 4) = v76;
              v77[515] = v93 + 1;
            }
            ++v78;
            v80 += 16;
          }
          while ( v78 != 1820 );
          ++v76;
          v65 = v102;
          if ( v76 != 256 )
            continue;
          break;
        }
        v99 = v77;
        sodium_memzero((__int64)v102, 0xE400u);
        free(v102);
        sodium_memzero((__int64)v34, 0x1200u);
        free(v34);
        sodium_memzero((__int64)&v110, 8u);
        sodium_memzero((__int64)v109, 0x1300u);
        sub_1004BE8C0(v99);
        if ( (unsigned int)sub_1004BE9D4(v99) )
          return v107;
      }
      else
      {
LABEL_117:
        v101 = 0;
LABEL_119:
        free(v101);
        sodium_memzero((__int64)v34, 0x1200u);
        free(v34);
        sodium_memzero((__int64)&v110, 8u);
        sodium_memzero((__int64)v109, 0x1300u);
      }
    }
    v29 = v107;
    goto LABEL_121;
  }
  sodium_memzero(v21, 0x54F8u);
LABEL_116:
  free((void *)v21);
  return 0;
}
