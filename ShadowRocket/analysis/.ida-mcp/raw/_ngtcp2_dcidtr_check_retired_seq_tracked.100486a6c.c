// _ngtcp2_dcidtr_check_retired_seq_tracked @ 0x100486a6c
__int64 __fastcall ngtcp2_dcidtr_check_retired_seq_tracked(__int64 a1, __int64 a2)
{
  __int64 v2; // x8
  __int64 *v3; // x9
  __int64 v4; // t1

  v2 = *(_QWORD *)(a1 + 3072);
  if ( !v2 )
    return 0;
  v3 = (__int64 *)(a1 + 2944);
  while ( 1 )
  {
    v4 = *v3++;
    if ( v4 == a2 )
      break;
    if ( !--v2 )
      return 0;
  }
  return 1;
}
