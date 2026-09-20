// _ngtcp2_rob_first_gap_offset @ 0x10049458c
__int64 __fastcall ngtcp2_rob_first_gap_offset(__int64 a1)
{
  _QWORD *v1; // x0
  __int64 v2; // x1

  v1 = ngtcp2_ksl_begin(a1);
  if ( v2 == *((_DWORD *)v1 + 70) && !*v1 )
    return -1;
  else
    return *(_QWORD *)(v1[34] + v2 * *((unsigned __int16 *)v1 + 142));
}
