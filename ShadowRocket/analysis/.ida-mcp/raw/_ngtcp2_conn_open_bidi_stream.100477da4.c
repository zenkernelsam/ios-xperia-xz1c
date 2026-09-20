// _ngtcp2_conn_open_bidi_stream @ 0x100477da4
__int64 __fastcall ngtcp2_conn_open_bidi_stream(_QWORD *a1, _QWORD *a2, __int64 a3)
{
  unsigned __int64 v6; // x0
  unsigned __int64 v7; // x8
  bool v8; // cf
  unsigned __int64 v9; // x8
  __int64 inited; // x21
  __int64 v12; // x0
  __int64 v13; // x22
  __int64 v14; // x8

  v6 = ngtcp2_ord_stream_id(a1[911]);
  v7 = a1[910];
  v8 = v7 >= v6;
  v9 = v7 - v6;
  if ( !v8 || v9 == -1 )
    return 4294967090LL;
  v12 = ngtcp2_objalloc_strm_get(a1 + 16);
  if ( !v12 )
    return 4294966795LL;
  v13 = v12;
  inited = ngtcp2_conn_init_stream((__int64)a1, v12, a1[911], a3);
  if ( (_DWORD)inited )
  {
    ngtcp2_opl_push(a1 + 23, v13);
  }
  else
  {
    v14 = a1[911];
    *a2 = v14;
    a1[911] = v14 + 4;
  }
  return inited;
}
