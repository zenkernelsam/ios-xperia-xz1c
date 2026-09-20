// _ngtcp2_gaptr_get_first_gap_after @ 0x100487d1c
__int64 __fastcall ngtcp2_gaptr_get_first_gap_after(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  __int64 v5; // x0
  __int64 v6; // x1
  _QWORD v7[2]; // [xsp+0h] [xbp-20h] BYREF

  result = ngtcp2_ksl_len(a1);
  if ( result )
  {
    v7[0] = a2;
    v7[1] = a2 + 1;
    v5 = ngtcp2_ksl_lower_bound_search(a1, v7, ngtcp2_ksl_range_exclusive_search);
    if ( v6 == *(_DWORD *)(v5 + 280) && !*(_QWORD *)v5 )
      sub_10052A6E8();
    return *(_QWORD *)(*(_QWORD *)(v5 + 272) + v6 * *(unsigned __int16 *)(v5 + 284));
  }
  return result;
}
