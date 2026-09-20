// _ngtcp2_pkt_encode_new_token_frame @ 0x100490044
__int64 __fastcall ngtcp2_pkt_encode_new_token_frame(_BYTE *a1, unsigned __int64 a2, __int64 a3)
{
  __int64 v6; // x0
  __int64 v7; // x8
  unsigned __int64 v8; // x20
  __int64 v9; // x0

  v6 = ngtcp2_put_uvarintlen(*(_QWORD *)(a3 + 16), a2);
  v7 = *(_QWORD *)(a3 + 16);
  if ( !v7 )
    sub_10052B228(v6);
  v8 = v6 + v7 + 1;
  if ( v8 > a2 )
    return -202;
  *a1 = 7;
  v9 = ngtcp2_put_uvarint(a1 + 1, *(_QWORD *)(a3 + 16));
  if ( ngtcp2_cpymem(v9, *(_QWORD *)(a3 + 8), *(_QWORD *)(a3 + 16)) - (_QWORD)a1 != v8 )
    sub_10052B200();
  return v8;
}
