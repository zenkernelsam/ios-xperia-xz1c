// _ngtcp2_conn_extend_max_offset @ 0x10047cb10
__int64 __fastcall ngtcp2_conn_extend_max_offset(__int64 result, unsigned __int64 a2)
{
  unsigned __int64 v2; // x8
  __int64 v3; // x8

  if ( a2 >> 62 || (v2 = *(_QWORD *)(result + 6032), v2 > 0x3FFFFFFFFFFFFFFFLL - a2) )
    v3 = 0x3FFFFFFFFFFFFFFFLL;
  else
    v3 = v2 + a2;
  *(_QWORD *)(result + 6032) = v3;
  return result;
}
