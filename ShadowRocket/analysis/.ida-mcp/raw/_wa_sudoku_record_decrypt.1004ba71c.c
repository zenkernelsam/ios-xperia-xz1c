// _wa_sudoku_record_decrypt @ 0x1004ba71c
__int64 wa_sudoku_record_decrypt(
        __int64 a1,
        __int64 a2,
        unsigned __int64 a3,
        unsigned __int64 *a4,
        unsigned __int64 *a5,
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
        ...)
{
  bool v18; // zf
  __int64 result; // x0
  unsigned int v22; // w8
  int v23; // w8
  __int64 v24; // x24
  unsigned __int64 v25; // x27
  unsigned __int64 v26; // x28
  unsigned __int64 v27; // x9
  __int64 v28; // x23
  unsigned int v29; // w8
  __int64 v30; // x23
  unsigned int v31; // t1
  unsigned int v32; // w1
  unsigned __int64 v33; // x12
  unsigned int v34; // w9
  bool v35; // cf
  unsigned int v36; // w9
  unsigned __int64 v37; // x25
  unsigned __int64 v38; // x24
  unsigned __int64 v39; // x8
  bool v40; // cc
  char v41; // [xsp+Ch] [xbp-D4h]
  __int64 v42; // [xsp+10h] [xbp-D0h]
  int v43; // [xsp+1Ch] [xbp-C4h]
  unsigned __int64 v44; // [xsp+20h] [xbp-C0h]
  __int64 v45; // [xsp+28h] [xbp-B8h]
  __int64 v46; // [xsp+30h] [xbp-B0h]
  unsigned __int64 v47; // [xsp+38h] [xbp-A8h]
  unsigned int v48; // [xsp+44h] [xbp-9Ch]
  __int64 v49; // [xsp+48h] [xbp-98h]
  unsigned __int64 v50; // [xsp+50h] [xbp-90h] BYREF
  void *v51; // [xsp+58h] [xbp-88h] BYREF
  __int64 v52; // [xsp+60h] [xbp-80h] BYREF
  _BYTE v53[32]; // [xsp+68h] [xbp-78h] BYREF

  if ( !a1 )
    return 0xFFFFFFFFLL;
  if ( a3 )
    v18 = a2 == 0;
  else
    v18 = 0;
  result = 0xFFFFFFFFLL;
  if ( v18 )
    return result;
  if ( !a4 )
    return result;
  if ( !a5 )
    return result;
  *a4 = 0;
  v22 = *(unsigned __int8 *)(a1 + 109);
  if ( v22 > 2 )
    return result;
  if ( !*(_BYTE *)(a1 + 109) )
  {
    v23 = pthread_once(&stru_100801018, (void (*)(void))sub_1004BAB94);
    result = 0xFFFFFFFFLL;
    if ( v23 || dword_100801028 < 0 )
      return result;
    v22 = *(unsigned __int8 *)(a1 + 109);
  }
  if ( v22 == 2 )
  {
    if ( !(unsigned int)sub_1004B9FDC(a1) )
      return 0xFFFFFFFFLL;
    v24 = *(_QWORD *)(a1 + 112);
  }
  else
  {
    v24 = 0;
  }
  if ( !(unsigned int)sub_1004BA52C(a2, a3, a5, &v52, &v51) )
    return 0xFFFFFFFFLL;
  if ( *(_BYTE *)(a1 + 109) == 1 )
  {
    if ( !a3 )
    {
      free(v51);
      return 0;
    }
    if ( sudoku_buf_cat(a5, v52, a3) )
    {
      *a4 = a3;
      free(v51);
      return 1;
    }
    goto LABEL_51;
  }
  if ( a3 >= 2 )
  {
    v25 = 0;
    v26 = *a5;
    v43 = *(_DWORD *)(a1 + 80);
    v42 = *(_QWORD *)(a1 + 88);
    v41 = *(_BYTE *)(a1 + 108);
    v45 = v24;
    v46 = v52;
    v27 = a3;
    v44 = *a5;
    while ( 1 )
    {
      v28 = v46 + v25;
      v29 = __rev16(*(unsigned __int16 *)(v46 + v25));
      v50 = 0;
      if ( v29 < 0x1C )
        break;
      if ( v27 < v29 + 2 )
        goto LABEL_41;
      v31 = *(_DWORD *)(v28 + 2);
      v30 = v28 + 2;
      v32 = bswap32(v31);
      v33 = bswap64(*(_QWORD *)(v30 + 4));
      if ( *(_BYTE *)(a1 + 108) )
      {
        v34 = *(_DWORD *)(a1 + 80);
        if ( v32 < v34 || v32 == v34 && *(_QWORD *)(a1 + 88) != v33 )
          break;
        v35 = v32 >= v34;
        v36 = v32 - v34;
        if ( v36 != 0 && v35 && v36 > 8 )
          break;
      }
      v47 = v33;
      v49 = v29 + 2;
      v37 = v29 - 12;
      v48 = v32;
      sub_1004BA5D8(a1 + 32);
      v38 = *a5;
      if ( (unsigned int)sudoku_buf_ensure(a5, v37 - 16) )
        goto LABEL_43;
      v26 = v37 - 16 + v38;
      if ( *(_BYTE *)(a1 + 109) == 2 )
      {
        if ( !(unsigned int)sub_1004BAA94(*(_QWORD *)(v45 + 8), a5[2] + v38, &v50, v30 + 12, v37, v30, v53) )
          goto LABEL_43;
      }
      else if ( (unsigned int)crypto_aead_chacha20poly1305_ietf_decrypt(a5[2] + v38, &v50, 0, v30 + 12, v37) )
      {
LABEL_43:
        sodium_memzero((__int64)v53, 0x20u);
        break;
      }
      *a5 += v50;
      *(_DWORD *)(a1 + 80) = v48;
      *(_QWORD *)(a1 + 88) = v47 + 1;
      *(_BYTE *)(a1 + 108) = 1;
      v25 += v49;
      *a4 = v25;
      sodium_memzero((__int64)v53, 0x20u);
      v27 = a3 - v25;
      if ( a3 - v25 <= 1 )
        goto LABEL_41;
    }
    v39 = a5[2];
    if ( v39 )
      v40 = v26 > v44;
    else
      v40 = 0;
    if ( v40 )
      sodium_memzero(v39 + v44, v26 - v44);
    *a5 = v44;
    *(_DWORD *)(a1 + 80) = v43;
    *(_QWORD *)(a1 + 88) = v42;
    *(_BYTE *)(a1 + 108) = v41;
    *a4 = 0;
LABEL_51:
    free(v51);
    return 0xFFFFFFFFLL;
  }
  v25 = 0;
LABEL_41:
  free(v51);
  return v25 != 0;
}
