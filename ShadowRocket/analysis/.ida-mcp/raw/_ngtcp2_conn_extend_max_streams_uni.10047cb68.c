// _ngtcp2_conn_extend_max_streams_uni @ 0x10047cb68
__int64 __fastcall ngtcp2_conn_extend_max_streams_uni(__int64 result, unsigned __int64 a2)
{
  __int64 v2; // x8
  unsigned __int64 v3; // x9

  v2 = 0x1000000000000000LL;
  if ( a2 <= 0x1000000000000000LL )
  {
    v3 = *(_QWORD *)(result + 7616);
    if ( v3 <= 0x1000000000000000LL - a2 )
      v2 = v3 + a2;
  }
  *(_QWORD *)(result + 7616) = v2;
  return result;
}
