// _ngtcp2_gaptr_is_pushed @ 0x100487d98
__int64 __fastcall ngtcp2_gaptr_is_pushed(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0
  __int64 v5; // x0
  __int64 v6; // x1
  __int64 v7; // x1
  _QWORD v8[2]; // [xsp+0h] [xbp-30h] BYREF
  _QWORD v9[2]; // [xsp+10h] [xbp-20h] BYREF

  v9[0] = a2;
  v9[1] = a3 + a2;
  result = ngtcp2_ksl_len(a1);
  if ( result )
  {
    v5 = ngtcp2_ksl_lower_bound_search(a1, v9, ngtcp2_ksl_range_exclusive_search);
    if ( v6 == *(_DWORD *)(v5 + 280) && !*(_QWORD *)v5 )
      sub_10052A710();
    v8[0] = ngtcp2_range_intersect(v9, *(_QWORD *)(v5 + 272) + v6 * *(unsigned __int16 *)(v5 + 284));
    v8[1] = v7;
    return ngtcp2_range_len(v8) == 0;
  }
  return result;
}
