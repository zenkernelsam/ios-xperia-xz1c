// _ngtcp2_ppe_padding_size @ 0x1004912c8
unsigned __int64 __fastcall ngtcp2_ppe_padding_size(_QWORD *a1, unsigned __int64 a2)
{
  __int64 v4; // x21
  unsigned __int64 v5; // x22
  unsigned __int64 v6; // x0
  unsigned __int64 v7; // x8
  bool v8; // cf
  unsigned __int64 v9; // x8
  unsigned __int64 v10; // x9
  unsigned __int64 v11; // x10
  unsigned __int64 v12; // x20
  __int64 v13; // x0

  v4 = a1[4];
  v5 = a1[3] - a1[2] + *(_QWORD *)(v4 + 8);
  v6 = ngtcp2_buf_cap(a1);
  if ( a2 >= v6 )
    v7 = v6;
  else
    v7 = a2;
  v8 = v7 >= v5;
  v9 = v7 - v5;
  if ( !v8 )
    v9 = 0;
  v10 = a1[8] + 20LL;
  v11 = v10 - v5;
  if ( v9 > v10 - v5 )
    v11 = v9;
  if ( v10 <= v5 )
    v12 = v9;
  else
    v12 = v11;
  v13 = a1[3];
  if ( a1[1] - v13 < v12 + *(_QWORD *)(v4 + 8) )
    sub_10052B548();
  if ( v12 )
    a1[3] = ngtcp2_setmem(v13, 0, v12);
  return v12;
}
