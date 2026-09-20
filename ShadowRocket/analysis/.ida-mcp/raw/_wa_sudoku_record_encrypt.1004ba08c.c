// _wa_sudoku_record_encrypt @ 0x1004ba08c
bool __fastcall wa_sudoku_record_encrypt(
        __int64 a1,
        __int64 a2,
        unsigned __int64 a3,
        unsigned __int64 *a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12,
        __int64 a13,
        __int64 a14,
        __int64 a15,
        __int64 a16,
        __int64 a17,
        void *a18,
        __int64 a19,
        __int64 a20,
        __int128 a21,
        __int64 a22)
{
  _BOOL8 v24; // x23
  bool v25; // zf
  unsigned int v28; // w8
  _QWORD *v30; // x26
  unsigned __int64 v31; // x25
  int v32; // w22
  __int64 v33; // x23
  __int64 v34; // x24
  int v35; // w27
  __int64 v36; // x9
  unsigned __int64 v37; // x8
  unsigned __int64 v38; // x27
  unsigned __int64 v39; // x28
  unsigned __int64 v40; // x22
  __int64 v41; // x8
  __int64 v42; // x8
  __int64 v43; // x9
  __int64 *v44; // x8
  unsigned __int64 v45; // x26
  unsigned __int64 v46; // x25
  __int64 v47; // x23
  __int64 v48; // x24
  __int64 v49; // x24
  __int64 v50; // x28
  __int64 v51; // x28
  __int64 v52; // x8
  __int64 v53; // x8
  bool v54; // cf
  __int64 v55; // x8
  unsigned __int64 v56; // x9
  __int64 v57; // x8
  unsigned __int64 v58; // x8
  int v59; // [xsp+Ch] [xbp-E4h]
  __int64 v60; // [xsp+10h] [xbp-E0h]
  __int64 v61; // [xsp+18h] [xbp-D8h]
  int v62; // [xsp+24h] [xbp-CCh]
  _QWORD *v63; // [xsp+28h] [xbp-C8h]
  __int64 v64; // [xsp+30h] [xbp-C0h]
  __int64 v65; // [xsp+38h] [xbp-B8h] BYREF
  __int64 v66; // [xsp+40h] [xbp-B0h] BYREF
  void *v67; // [xsp+48h] [xbp-A8h] BYREF
  __int64 v68; // [xsp+50h] [xbp-A0h] BYREF
  __int64 __buf; // [xsp+58h] [xbp-98h] BYREF
  __int64 v70; // [xsp+64h] [xbp-8Ch] BYREF
  int v71; // [xsp+6Ch] [xbp-84h]
  _BYTE v72[32]; // [xsp+70h] [xbp-80h] BYREF

  if ( !a1 )
    return 0;
  v24 = 0;
  if ( a3 )
    v25 = a2 == 0;
  else
    v25 = 0;
  if ( !v25 && a4 )
  {
    v28 = *(unsigned __int8 *)(a1 + 109);
    if ( v28 > 2 )
      return 0;
    if ( !*(_BYTE *)(a1 + 109) )
    {
      v24 = 0;
      if ( pthread_once(&stru_100801018, (void (*)(void))sub_1004BAB94) || dword_100801028 < 0 )
        return v24;
      v28 = *(unsigned __int8 *)(a1 + 109);
    }
    if ( v28 == 2 )
    {
      if ( !(unsigned int)sub_1004B9FDC(a1) )
        return 0;
      v30 = *(_QWORD **)(a1 + 112);
    }
    else
    {
      v30 = 0;
    }
    if ( !(unsigned int)sub_1004BA52C(a2, a3, a4, &v68, &v67) )
      return 0;
    if ( *(_BYTE *)(a1 + 109) != 1 )
    {
      if ( !a3 )
      {
LABEL_50:
        free(v67);
        return 1;
      }
      v31 = *a4;
      v32 = *(_DWORD *)(a1 + 64);
      v33 = *(_QWORD *)(a1 + 72);
      v34 = *(_QWORD *)(a1 + 96);
      v35 = *(_DWORD *)(a1 + 104);
      v36 = ((a3 - 1) * (unsigned __int128)0x1D03495F4FCC0BuLL) >> 64;
      v37 = (v36 + ((a3 - 1 - v36) >> 1)) >> 15;
      if ( v37 < ~a3 / 0x1E && !(unsigned int)sudoku_buf_ensure(a4, a3 + 30 * v37 + 30) )
      {
        v59 = v35;
        v60 = v34;
        v61 = v33;
        v62 = v32;
        v38 = 0;
        v63 = v30;
        v64 = v68;
        v39 = v31;
        while ( 1 )
        {
          v65 = 0;
          v40 = a3 - v38 >= 0xFFE3 ? 65507LL : a3 - v38;
          LODWORD(v70) = bswap32(*(_DWORD *)(a1 + 64));
          v41 = *(_QWORD *)(a1 + 72);
          *(_QWORD *)(a1 + 72) = v41 + 1;
          BYTE4(v70) = HIBYTE(v41);
          BYTE5(v70) = BYTE6(v41);
          BYTE6(v70) = BYTE5(v41);
          HIBYTE(v70) = BYTE4(v41);
          LOBYTE(v71) = BYTE3(v41);
          BYTE1(v71) = BYTE2(v41);
          BYTE2(v71) = BYTE1(v41);
          HIBYTE(v71) = v41;
          sub_1004BA5D8(a1);
          if ( !(unsigned int)sudoku_buf_add_space(a4, v40 + 30, &v66) )
            break;
          v39 = *a4;
          *(_WORD *)v66 = bswap32(v40 + 28) >> 16;
          v42 = v66;
          v43 = v70;
          *(_DWORD *)(v66 + 10) = v71;
          *(_QWORD *)(v42 + 2) = v43;
          if ( *(_BYTE *)(a1 + 109) == 2 )
          {
            v44 = v30;
            v45 = v31;
            v46 = v39;
            v47 = *v44;
            v48 = v66;
            LODWORD(__buf) = 0;
            if ( !v47
              || (v65 = 0, !(unsigned int)sub_1002666DC(v47, 0, 0, v72, &v70))
              || !(unsigned int)sub_10026676C(v47, 0, &__buf, &v70, 12)
              || (v49 = v48 + 14, !(unsigned int)sub_10026676C(v47, v49, &__buf, v64 + v38, v40))
              || (v50 = (int)__buf, !(unsigned int)sub_100266C4C(v47, v49 + (int)__buf, &__buf))
              || (v51 = (int)__buf + v50, !(unsigned int)sub_10026651C(v47, 16, 16, v49 + v51)) )
            {
              v39 = v46;
              v31 = v45;
              break;
            }
            v52 = (int)v51 + 16;
            v65 = v52;
            v39 = v46;
            v31 = v45;
            v30 = v63;
          }
          else
          {
            if ( (unsigned int)crypto_aead_chacha20poly1305_ietf_encrypt(
                                 v66 + 14,
                                 &v65,
                                 v64 + v38,
                                 v40,
                                 (__int64)&v70,
                                 12) )
              break;
            v52 = v65;
          }
          if ( v52 != v40 + 16 )
            break;
          if ( *(_BYTE *)(a1 + 109) != 1 )
          {
            v53 = *(_QWORD *)(a1 + 96);
            v54 = __CFADD__(v53, v40);
            v55 = v53 + v40;
            v56 = v54 ? -1LL : v55;
            *(_QWORD *)(a1 + 96) = v56;
            v57 = *(unsigned int *)(a1 + 104);
            if ( v56 >= (v57 << 25) + 0x2000000 )
            {
              ++*(_DWORD *)(a1 + 64);
              *(_DWORD *)(a1 + 104) = v57 + 1;
              __buf = 0;
              do
                arc4random_buf(&__buf, 8u);
              while ( (unsigned __int64)(__buf + 1) < 2 );
              *(_QWORD *)(a1 + 72) = __buf;
            }
          }
          v38 += v40;
          sodium_memzero((__int64)v72, 0x20u);
          if ( v38 >= a3 )
            goto LABEL_50;
        }
        sodium_memzero((__int64)v72, 0x20u);
        v58 = a4[2];
        v32 = v62;
        v34 = v60;
        v33 = v61;
        v35 = v59;
        if ( v58 && v39 > v31 )
          sodium_memzero(v58 + v31, v39 - v31);
      }
      *a4 = v31;
      *(_DWORD *)(a1 + 64) = v32;
      *(_QWORD *)(a1 + 72) = v33;
      *(_QWORD *)(a1 + 96) = v34;
      *(_DWORD *)(a1 + 104) = v35;
      free(v67);
      return 0;
    }
    if ( a3 )
      v24 = sudoku_buf_cat(a4, v68, a3) != 0;
    else
      v24 = 1;
    free(v67);
  }
  return v24;
}
