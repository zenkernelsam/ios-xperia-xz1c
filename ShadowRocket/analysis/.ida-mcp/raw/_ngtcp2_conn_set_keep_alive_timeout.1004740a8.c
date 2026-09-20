// _ngtcp2_conn_set_keep_alive_timeout @ 0x1004740a8
__int64 __fastcall ngtcp2_conn_set_keep_alive_timeout(__int64 result, __int64 a2)
{
  __int64 v2; // x8

  if ( a2 )
    v2 = a2;
  else
    v2 = -1;
  *(_QWORD *)(result + 8080) = v2;
  return result;
}
