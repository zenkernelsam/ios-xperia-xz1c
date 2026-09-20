// _nghttp3_conn_unschedule_stream @ 0x10046391c
__int64 __fastcall nghttp3_conn_unschedule_stream(__int64 a1, __int64 a2)
{
  unsigned int v2; // w8

  v2 = *(_DWORD *)(a2 + 48);
  if ( v2 >= 8 )
    sub_100526458(a1, a2);
  return nghttp3_tnode_unschedule(a2 + 24, a1 + 40LL * v2 + 1768);
}
