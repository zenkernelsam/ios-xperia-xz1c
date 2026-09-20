// _ngtcp2_conn_get_cwnd_left @ 0x10047d9e8
unsigned __int64 __fastcall ngtcp2_conn_get_cwnd_left(__int64 a1)
{
  unsigned __int64 v1; // x8
  unsigned __int64 v2; // x9
  bool v3; // cf
  unsigned __int64 v4; // x8

  v1 = *(_QWORD *)(a1 + 8352);
  v2 = *(_QWORD *)(a1 + 8328);
  v3 = v2 >= v1;
  v4 = v2 - v1;
  if ( v3 )
    return v4;
  else
    return 0;
}
