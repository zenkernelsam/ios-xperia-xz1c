// _ngtcp2_pkt_encode_datagram_frame @ 0x10049013c
__int64 __fastcall ngtcp2_pkt_encode_datagram_frame(_BYTE *a1, unsigned __int64 a2, __int64 *a3)
{
  unsigned __int64 v6; // x0
  __int64 v7; // x1
  unsigned __int64 v8; // x22
  __int64 v9; // x8
  unsigned __int64 v10; // x21
  __int64 v11; // x0
  _BYTE *v12; // x0
  unsigned __int64 v13; // x8
  __int64 v14; // x22
  unsigned __int64 i; // x23
  __int64 v16; // x9
  __int64 v17; // x2

  v6 = ngtcp2_vec_len(a3[3], a3[2]);
  v8 = v6;
  v9 = *a3;
  if ( *a3 == 48 )
  {
    v10 = v6 + 1;
  }
  else
  {
    v11 = ngtcp2_put_uvarintlen(v6, v7);
    v9 = *a3;
    if ( (unsigned __int64)(*a3 - 50) <= 0xFFFFFFFFFFFFFFFDLL )
      sub_10052B278(v11);
    v10 = v11 + v8 + 1;
  }
  if ( v10 > a2 )
    return -202;
  *a1 = v9;
  v12 = a1 + 1;
  if ( *a3 == 49 )
    v12 = (_BYTE *)ngtcp2_put_uvarint(v12, v8);
  v13 = a3[2];
  if ( v13 )
  {
    v14 = 0;
    for ( i = 0; i < v13; ++i )
    {
      v16 = a3[3];
      v17 = *(_QWORD *)(v16 + v14 + 8);
      if ( v17 )
      {
        v12 = (_BYTE *)ngtcp2_cpymem(v12, *(_QWORD *)(v16 + v14), v17);
        v13 = a3[2];
      }
      v14 += 16;
    }
  }
  if ( v12 - a1 != v10 )
    sub_10052B2A0();
  return v10;
}
