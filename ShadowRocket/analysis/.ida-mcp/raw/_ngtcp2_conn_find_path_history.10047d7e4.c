// _ngtcp2_conn_find_path_history @ 0x10047d7e4
__int64 __fastcall ngtcp2_conn_find_path_history(__int64 a1, __int64 a2, unsigned __int64 a3)
{
  __int64 v3; // x24
  __int64 i; // x22
  __int64 v8; // x0
  unsigned __int64 v9; // x8
  __int64 v11; // x23

  v3 = *(_QWORD *)(a1 + 9424);
  if ( v3 )
  {
    for ( i = 0; i != v3; ++i )
    {
      v8 = ngtcp2_ringbuf_get(a1 + 9384, i);
      v9 = *(_QWORD *)(v8 + 104);
      if ( v9 <= 0xFFFFFF744D368FFELL && v9 + 600000000000LL <= a3 )
        break;
      v11 = v8;
      if ( (unsigned int)ngtcp2_path_eq(a2) )
        return v11;
    }
  }
  return 0;
}
