// _ngtcp2_pkt_encode_stream_frame @ 0x10048f64c
__int64 __fastcall ngtcp2_pkt_encode_stream_frame(_BYTE *a1, unsigned __int64 a2, __int64 a3)
{
  char v6; // w24
  unsigned __int64 v7; // x0
  __int64 v8; // x21
  __int64 v9; // x1
  __int64 v10; // x21
  __int64 v11; // x8
  unsigned __int64 v12; // x23
  __int64 *v13; // x9
  __int64 v14; // t1
  unsigned __int64 v15; // x21
  _BYTE *v16; // x0
  unsigned __int64 v17; // x1
  __int64 v18; // x0
  __int64 v19; // x22
  unsigned __int64 v20; // x23
  __int64 v21; // x8
  __int64 v22; // x2
  __int64 v23; // x1

  if ( *(_DWORD *)(a3 + 12) )
    v6 = 3;
  else
    v6 = 2;
  v7 = *(_QWORD *)(a3 + 24);
  if ( v7 )
  {
    v6 |= 4u;
    v8 = ngtcp2_put_uvarintlen(v7, a2) + 1;
  }
  else
  {
    v8 = 1;
  }
  v10 = ngtcp2_put_uvarintlen(*(_QWORD *)(a3 + 16), a2) + v8;
  v11 = *(_QWORD *)(a3 + 32);
  if ( v11 )
  {
    v12 = 0;
    v13 = (__int64 *)(*(_QWORD *)(a3 + 40) + 8LL);
    do
    {
      v14 = *v13;
      v13 += 2;
      v12 += v14;
      --v11;
    }
    while ( v11 );
  }
  else
  {
    v12 = 0;
  }
  v15 = v10 + v12 + ngtcp2_put_uvarintlen(v12, v9);
  if ( v15 > a2 )
    return -202;
  *a1 = v6 | 8;
  *(_BYTE *)(a3 + 8) = v6;
  v16 = (_BYTE *)ngtcp2_put_uvarint(a1 + 1, *(_QWORD *)(a3 + 16));
  v17 = *(_QWORD *)(a3 + 24);
  if ( v17 )
    v16 = (_BYTE *)ngtcp2_put_uvarint(v16, v17);
  v18 = ngtcp2_put_uvarint(v16, v12);
  if ( *(_QWORD *)(a3 + 32) )
  {
    v19 = 0;
    v20 = 0;
    do
    {
      v21 = *(_QWORD *)(a3 + 40);
      v22 = *(_QWORD *)(v21 + v19 + 8);
      if ( !v22 )
        sub_10052AF58(v18);
      v23 = *(_QWORD *)(v21 + v19);
      if ( !v23 )
        sub_10052AF30(v18);
      v18 = ngtcp2_cpymem(v18, v23, v22);
      ++v20;
      v19 += 16;
    }
    while ( v20 < *(_QWORD *)(a3 + 32) );
  }
  if ( v18 - (_QWORD)a1 != v15 )
    sub_10052AF80();
  return v15;
}
