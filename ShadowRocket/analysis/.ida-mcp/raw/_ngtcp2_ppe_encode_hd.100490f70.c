// _ngtcp2_ppe_encode_hd @ 0x100490f70
__int64 __fastcall ngtcp2_ppe_encode_hd(_QWORD *a1, __int64 a2)
{
  __int64 v4; // x8
  _BYTE *v5; // x0
  __int64 v6; // x22
  unsigned __int64 v7; // x21
  unsigned __int64 v8; // x8
  unsigned __int64 v9; // x1
  __int64 v10; // x9
  __int64 v11; // x0
  __int64 v12; // x9
  __int64 v13; // x21
  __int64 v15; // x8
  __int64 v16; // x9

  v4 = a1[1];
  v5 = (_BYTE *)a1[3];
  v6 = a1[4];
  v7 = v4 - (_QWORD)v5;
  v8 = *(_QWORD *)(v6 + 8);
  v9 = v7 - v8;
  if ( v7 <= v8 )
    return 4294967094LL;
  v10 = *(_QWORD *)a2;
  if ( (*(_BYTE *)(a2 + 109) & 1) != 0 )
  {
    v12 = v10 + *(_QWORD *)(a2 + 32) + 7;
    a1[7] = v12;
    if ( *(_BYTE *)(a2 + 108) == 16 )
    {
      v12 = *(_QWORD *)(a2 + 80) + a1[7] + ngtcp2_put_uvarintlen(*(_QWORD *)(a2 + 80), v9);
      a1[7] = v12;
      v5 = (_BYTE *)a1[3];
      v8 = *(_QWORD *)(v6 + 8);
    }
    a1[8] = v12 + 4;
    v11 = ngtcp2_pkt_encode_hd_long(v5, v7 - v8, a2);
  }
  else
  {
    a1[8] = v10 + 1;
    v11 = ngtcp2_pkt_encode_hd_short(v5, v9, (__int64 *)a2);
  }
  v13 = v11;
  if ( (v11 & 0x8000000000000000LL) == 0 )
  {
    a1[3] += v11;
    if ( ngtcp2_buf_cap(a1) >= (unsigned __int64)(a1[8] + 20LL) )
    {
      v15 = *(_QWORD *)(a2 + 88);
      a1[6] = v13;
      v16 = *(_QWORD *)(a2 + 64);
      a1[9] = v15;
      a1[10] = v16;
      return 0;
    }
    return 4294967094LL;
  }
  return v13;
}
