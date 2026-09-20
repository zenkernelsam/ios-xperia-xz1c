// _ngtcp2_ppe_dgram_padding_size @ 0x100491374
__int64 __fastcall ngtcp2_ppe_dgram_padding_size(_QWORD *a1, unsigned __int64 a2)
{
  __int64 v4; // x21
  __int64 v5; // x22
  unsigned __int64 v6; // x23
  unsigned __int64 v7; // x24
  unsigned __int64 v8; // x8
  bool v9; // cf
  unsigned __int64 v10; // x8
  unsigned __int64 v11; // x9
  __int64 v12; // x10
  __int64 v13; // x20
  __int64 v14; // x0

  v4 = a1[4];
  v5 = a1[5];
  v6 = a1[3] - a1[2] + *(_QWORD *)(v4 + 8);
  v7 = v6 + v5;
  v8 = ngtcp2_buf_cap(a1) + v5;
  if ( a2 < v8 )
    v8 = a2;
  v9 = v8 >= v7;
  v10 = v8 - v7;
  if ( !v9 )
    v10 = 0;
  v11 = a1[8] + 20LL;
  v12 = v11 - v6;
  if ( v10 > v11 - v6 )
    v12 = v10;
  if ( v11 <= v6 )
    v13 = v10;
  else
    v13 = v12;
  v14 = a1[3];
  if ( a1[1] - v14 < (unsigned __int64)(v13 + *(_QWORD *)(v4 + 8)) )
    sub_10052B570();
  if ( v13 )
    a1[3] = ngtcp2_setmem(v14, 0, v13);
  return v13;
}
