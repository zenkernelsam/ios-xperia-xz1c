// _ngtcp2_conn_init_stream @ 0x1004751f0
__int64 __fastcall ngtcp2_conn_init_stream(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v4; // x8
  int v7; // w9
  int v8; // w10
  bool v9; // zf
  __int64 v10; // x9
  __int64 v11; // x10
  __int64 v12; // x7
  __int64 v13; // x0
  __int64 v14; // x20

  v4 = *(_QWORD *)(a1 + 7312);
  if ( !v4 )
    sub_100528410();
  v7 = a3 & 1;
  v8 = *(_DWORD *)(a1 + 9992);
  if ( (a3 & 2) != 0 )
  {
    v12 = *(_QWORD *)(a1 + 9920);
    if ( v7 == v8 )
    {
      ngtcp2_strm_init(a2, a3, 0, 0, *(_QWORD *)(v4 + 208), a4, a1, v12);
      ngtcp2_strm_shutdown(a2, 1);
    }
    else
    {
      ngtcp2_strm_init(a2, a3, 0, *(_QWORD *)(a1 + 7144), 0, a4, a1, v12);
      ngtcp2_strm_shutdown(a2, 2);
      *(_DWORD *)(a2 + 200) |= 0x40u;
    }
  }
  else
  {
    v9 = v7 == v8;
    v10 = 192;
    if ( v9 )
      v10 = 200;
    v11 = 7136;
    if ( v9 )
      v11 = 7128;
    ngtcp2_strm_init(a2, a3, 0, *(_QWORD *)(a1 + v11), *(_QWORD *)(v4 + v10), a4, a1, *(_QWORD *)(a1 + 9920));
  }
  v13 = ngtcp2_map_insert(a1 + 8160, *(_QWORD *)(a2 + 176), a2);
  v14 = v13;
  if ( (_DWORD)v13 )
  {
    if ( (_DWORD)v13 == -201 )
      sub_1005283E8();
    ngtcp2_strm_free(a2);
  }
  return v14;
}
