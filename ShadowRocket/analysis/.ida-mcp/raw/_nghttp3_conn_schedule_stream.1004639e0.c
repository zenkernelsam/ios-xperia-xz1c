// _nghttp3_conn_schedule_stream @ 0x1004639e0
__int64 __fastcall nghttp3_conn_schedule_stream(__int64 a1, __int64 a2)
{
  unsigned int v2; // w8
  __int64 result; // x0

  v2 = *(_DWORD *)(a2 + 48);
  if ( v2 >= 8 )
    sub_100526458(a1, a2);
  result = nghttp3_tnode_schedule(a2 + 24, a1 + 40LL * v2 + 1768, *(_QWORD *)(a2 + 496));
  if ( !(_DWORD)result )
    *(_QWORD *)(a2 + 496) = 0;
  return result;
}
