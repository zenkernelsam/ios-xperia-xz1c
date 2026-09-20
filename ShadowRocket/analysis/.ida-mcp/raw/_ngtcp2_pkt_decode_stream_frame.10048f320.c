// _ngtcp2_pkt_decode_stream_frame @ 0x10048f320
__int64 __fastcall ngtcp2_pkt_decode_stream_frame(__int64 a1, _BYTE *a2, unsigned __int64 a3)
{
  unsigned __int8 *v6; // x23
  char v7; // w25
  __int64 uvarintlen; // x0
  unsigned __int64 v9; // x26
  unsigned __int64 v10; // x22
  unsigned __int8 *v12; // x22
  __int64 v13; // x24
  unsigned __int64 v14; // x26
  unsigned __int8 *uvarint; // x1
  __int64 v16; // x0
  __int64 v17; // x0
  unsigned __int64 v18; // x27
  unsigned __int64 v19; // x28
  __int64 v20; // x9
  unsigned __int8 *v21; // x8
  unsigned __int8 **v22; // x10
  unsigned __int64 v23; // [xsp+0h] [xbp-60h] BYREF
  unsigned __int64 v24; // [xsp+8h] [xbp-58h] BYREF

  if ( a3 < 2 )
    return -217;
  v6 = a2 + 1;
  v7 = *a2;
  uvarintlen = ngtcp2_get_uvarintlen(a2 + 1);
  v9 = uvarintlen + 1;
  if ( uvarintlen + 1 > a3 )
    return -217;
  v12 = &v6[uvarintlen];
  if ( (v7 & 4) != 0 )
  {
    if ( uvarintlen + 2 > a3 )
      return -217;
    v16 = ngtcp2_get_uvarintlen(&v6[uvarintlen]);
    v9 += v16;
    if ( v9 > a3 )
      return -217;
    v12 += v16;
    if ( (v7 & 2) == 0 )
      goto LABEL_7;
LABEL_13:
    if ( v9 + 1 <= a3 )
    {
      v17 = ngtcp2_get_uvarintlen(v12);
      v18 = v17 + v9;
      v19 = a3 - (v17 + v9);
      if ( a3 >= v17 + v9 )
      {
        v13 = v17;
        ngtcp2_get_uvarint(&v23, v12);
        v14 = v23;
        if ( v19 >= v23 )
        {
          v10 = v23 + v18;
          goto LABEL_8;
        }
      }
    }
    return -217;
  }
  if ( (v7 & 2) != 0 )
    goto LABEL_13;
LABEL_7:
  v13 = 0;
  v14 = 0;
  v10 = a3;
LABEL_8:
  *(_QWORD *)a1 = 8;
  *(_BYTE *)(a1 + 8) = v7 & 0xF7;
  *(_DWORD *)(a1 + 12) = v7 & 1;
  uvarint = ngtcp2_get_uvarint(&v24, v6);
  *(_QWORD *)(a1 + 16) = v24;
  if ( (v7 & 4) != 0 )
    uvarint = ngtcp2_get_uvarint((unsigned __int64 *)(a1 + 24), uvarint);
  else
    *(_QWORD *)(a1 + 24) = 0;
  v20 = &a2[a3] - uvarint;
  v21 = &uvarint[v13];
  if ( (v7 & 2) != 0 )
    v20 = v14;
  if ( v20 )
  {
    v22 = *(unsigned __int8 ***)(a1 + 40);
    *v22 = v21;
    v22[1] = (unsigned __int8 *)v20;
    v21 += v20;
    v20 = 1;
  }
  *(_QWORD *)(a1 + 32) = v20;
  if ( v21 - a2 != v10 )
    sub_10052AF08();
  return v10;
}
