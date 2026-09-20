// _ngtcp2_conn_compute_pto @ 0x100472bd0
unsigned __int64 __fastcall ngtcp2_conn_compute_pto(_QWORD *a1, __int64 a2)
{
  __int64 v2; // x8
  unsigned __int64 v3; // x10

  if ( *(_DWORD *)(a2 + 1568) == 2 )
  {
    v2 = a1[914];
    if ( v2 )
      v2 = *(_QWORD *)(v2 + 272);
  }
  else
  {
    v2 = 0;
  }
  v3 = 4LL * a1[1030];
  if ( v3 <= 0xF4240 )
    v3 = 1000000;
  return a1[1029] + v2 + v3;
}
