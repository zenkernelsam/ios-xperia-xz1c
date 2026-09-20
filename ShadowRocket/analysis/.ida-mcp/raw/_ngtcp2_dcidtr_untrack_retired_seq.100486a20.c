// _ngtcp2_dcidtr_untrack_retired_seq @ 0x100486a20
__int64 __fastcall ngtcp2_dcidtr_untrack_retired_seq(__int64 result, __int64 a2)
{
  __int64 v2; // x9
  _QWORD *v3; // x10
  __int64 v4; // x11
  __int64 v5; // x9

  v2 = *(_QWORD *)(result + 3072);
  if ( v2 )
  {
    v3 = (_QWORD *)(result + 2944);
    v4 = *(_QWORD *)(result + 3072);
    while ( *v3 != a2 )
    {
      ++v3;
      if ( !--v4 )
        return result;
    }
    v5 = v2 - 1;
    if ( v4 != 1 )
      *v3 = *(_QWORD *)(result + 2944 + 8 * v5);
    *(_QWORD *)(result + 3072) = v5;
  }
  return result;
}
