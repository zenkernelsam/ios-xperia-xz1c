// _ngtcp2_pkt_encode_ack_frame @ 0x10048f78c
__int64 __fastcall ngtcp2_pkt_encode_ack_frame(_BYTE *a1, unsigned __int64 a2, _QWORD *a3)
{
  __int64 v6; // x21
  __int64 v7; // x1
  __int64 v8; // x23
  __int64 v9; // x1
  __int64 v10; // x21
  __int64 v11; // x1
  __int64 v12; // x1
  unsigned __int64 v13; // x21
  __int64 v14; // x23
  unsigned __int64 v15; // x24
  unsigned __int64 *v16; // x25
  unsigned __int64 v17; // x21
  __int64 v18; // x1
  __int64 v19; // x23
  __int64 v20; // x1
  __int64 v21; // x24
  __int64 v22; // x1
  _BYTE *v23; // x0
  _BYTE *v24; // x0
  _BYTE *v25; // x0
  _BYTE *v26; // x0
  __int64 v27; // x22
  unsigned __int64 v28; // x23
  unsigned __int64 *v29; // x24
  _BYTE *v30; // x0
  _BYTE *v31; // x0
  _BYTE *v32; // x0

  v6 = ngtcp2_put_uvarintlen(a3[1], a2);
  v8 = v6 + ngtcp2_put_uvarintlen(a3[2], v7);
  v10 = ngtcp2_put_uvarintlen(a3[8], v9);
  v13 = v8 + v10 + ngtcp2_put_uvarintlen(a3[7], v11) + 1;
  if ( a3[8] )
  {
    v14 = 0;
    v15 = 0;
    do
    {
      v16 = (unsigned __int64 *)(a3[9] + v14);
      v17 = ngtcp2_put_uvarintlen(*v16, v12) + v13;
      v13 = v17 + ngtcp2_put_uvarintlen(v16[1], v18);
      ++v15;
      v14 += 16;
    }
    while ( v15 < a3[8] );
  }
  if ( *a3 == 3 )
  {
    v19 = ngtcp2_put_uvarintlen(a3[4], v12);
    v21 = ngtcp2_put_uvarintlen(a3[5], v20);
    v13 += v19 + v21 + ngtcp2_put_uvarintlen(a3[6], v22);
  }
  if ( v13 > a2 )
    return -202;
  *a1 = *a3;
  v23 = (_BYTE *)ngtcp2_put_uvarint(a1 + 1, a3[1]);
  v24 = (_BYTE *)ngtcp2_put_uvarint(v23, a3[2]);
  v25 = (_BYTE *)ngtcp2_put_uvarint(v24, a3[8]);
  v26 = (_BYTE *)ngtcp2_put_uvarint(v25, a3[7]);
  if ( a3[8] )
  {
    v27 = 0;
    v28 = 0;
    do
    {
      v29 = (unsigned __int64 *)(a3[9] + v27);
      v30 = (_BYTE *)ngtcp2_put_uvarint(v26, *v29);
      v26 = (_BYTE *)ngtcp2_put_uvarint(v30, v29[1]);
      ++v28;
      v27 += 16;
    }
    while ( v28 < a3[8] );
  }
  if ( *a3 == 3 )
  {
    v31 = (_BYTE *)ngtcp2_put_uvarint(v26, a3[4]);
    v32 = (_BYTE *)ngtcp2_put_uvarint(v31, a3[5]);
    v26 = (_BYTE *)ngtcp2_put_uvarint(v32, a3[6]);
  }
  if ( v26 - a1 != v13 )
    sub_10052AFA8();
  return v13;
}
