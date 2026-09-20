// _ngtcp2_pkt_decode_ack_frame @ 0x10048edb0
__int64 __fastcall ngtcp2_pkt_decode_ack_frame(unsigned __int64 *a1, unsigned __int8 *a2, unsigned __int64 a3)
{
  unsigned __int8 *v6; // x22
  unsigned __int64 v7; // x26
  __int64 uvarintlen; // x0
  __int64 v9; // x24
  unsigned __int8 *v10; // x21
  __int64 v11; // x0
  unsigned __int64 v12; // x27
  __int64 v13; // x25
  __int64 v14; // x0
  unsigned __int64 v15; // x28
  __int64 v16; // x24
  unsigned __int8 *uvarint; // x0
  unsigned __int8 *v18; // x25
  unsigned __int64 v19; // x21
  unsigned __int64 v20; // x27
  __int64 v21; // x0
  unsigned __int64 v22; // x21
  unsigned __int8 *v24; // x25
  __int64 v25; // x8
  char v26; // w8
  char v27; // w28
  __int64 v28; // x0
  __int64 v29; // x28
  __int64 v30; // x0
  __int64 v31; // x25
  unsigned __int8 *v32; // x0
  unsigned __int8 *v33; // x0
  unsigned __int8 *v34; // x22
  __int64 v35; // x24
  unsigned __int64 *v36; // x23
  unsigned __int8 *v37; // x0
  unsigned __int64 v38; // x8
  unsigned __int64 v39; // x23
  unsigned __int8 *v40; // x22
  unsigned __int8 *v41; // x0
  unsigned __int8 *v42; // x0
  __int64 v43; // [xsp+8h] [xbp-68h]
  unsigned __int64 v44; // [xsp+10h] [xbp-60h] BYREF
  unsigned __int64 v45; // [xsp+18h] [xbp-58h] BYREF

  if ( a3 < 5 )
    return -217;
  v6 = a2 + 1;
  v7 = *a2;
  uvarintlen = ngtcp2_get_uvarintlen(a2 + 1);
  if ( uvarintlen + 4 > a3 )
    return -217;
  v9 = uvarintlen;
  v10 = &v6[uvarintlen];
  v11 = ngtcp2_get_uvarintlen(&v6[uvarintlen]);
  v12 = v9 + v11 + 3;
  if ( v12 > a3 )
    return -217;
  v13 = v11;
  v14 = ngtcp2_get_uvarintlen(&v10[v11]);
  v15 = v12 + v14 - 1;
  if ( a3 < v15 )
    return -217;
  v16 = v14;
  uvarint = ngtcp2_get_uvarint(&v44, &v10[v13]);
  if ( (v44 & 0x8000000000000000LL) != 0 )
    return -217;
  if ( a3 - v15 < 2 * v44 )
    return -217;
  v18 = uvarint;
  v19 = 2 * v44;
  v20 = v44;
  v21 = ngtcp2_get_uvarintlen(uvarint);
  v22 = v15 + v19 + v21 - 1;
  if ( v22 > a3 )
    return -217;
  v24 = &v18[v21];
  if ( v20 )
  {
    v25 = 0;
LABEL_12:
    v43 = v25;
    v26 = 1;
    while ( 1 )
    {
      v27 = v26;
      v28 = ngtcp2_get_uvarintlen(v24);
      v22 = v22 + v28 - 1;
      if ( v22 > a3 )
        return -217;
      v26 = 0;
      v24 += v28;
      if ( (v27 & 1) == 0 )
      {
        v25 = v43 + 1;
        if ( v43 + 1 != v20 )
          goto LABEL_12;
        break;
      }
    }
  }
  if ( (_DWORD)v7 == 3 )
  {
    v22 += 3LL;
    if ( v22 <= a3 )
    {
      v29 = 3;
      while ( 1 )
      {
        v30 = ngtcp2_get_uvarintlen(v24);
        v22 = v22 + v30 - 1;
        if ( v22 > a3 )
          break;
        v24 += v30;
        if ( !--v29 )
          goto LABEL_21;
      }
    }
    return -217;
  }
LABEL_21:
  if ( v20 >= 0x20 )
    v31 = 32;
  else
    v31 = v20;
  *a1 = v7;
  v32 = ngtcp2_get_uvarint(&v45, v6);
  a1[1] = v45;
  v33 = ngtcp2_get_uvarint(a1 + 2, v32);
  a1[3] = 0;
  a1[8] = v31;
  v34 = ngtcp2_get_uvarint(a1 + 7, &v33[v16]);
  if ( v20 )
  {
    v35 = 0;
    do
    {
      v36 = (unsigned __int64 *)(a1[9] + v35);
      v37 = ngtcp2_get_uvarint(v36, v34);
      v34 = ngtcp2_get_uvarint(v36 + 1, v37);
      v35 += 16;
    }
    while ( 16 * v31 != v35 );
    v38 = v31;
  }
  else
  {
    v38 = 0;
  }
  if ( v38 < v20 )
  {
    v39 = v20 - v31;
    do
    {
      v40 = &v34[ngtcp2_get_uvarintlen(v34)];
      v34 = &v40[ngtcp2_get_uvarintlen(v40)];
      --v39;
    }
    while ( v39 );
  }
  if ( (_DWORD)v7 == 3 )
  {
    v41 = ngtcp2_get_uvarint(a1 + 4, v34);
    v42 = ngtcp2_get_uvarint(a1 + 5, v41);
    v34 = ngtcp2_get_uvarint(a1 + 6, v42);
  }
  if ( v34 - a2 != v22 )
    sub_10052AE18();
  return v22;
}
