// _ngtcp2_gaptr_first_gap_offset @ 0x100487ce0
__int64 __fastcall ngtcp2_gaptr_first_gap_offset(__int64 a1)
{
  __int64 result; // x0
  __int64 v3; // x0
  __int64 v4; // x1

  result = ngtcp2_ksl_len(a1);
  if ( result )
  {
    v3 = ngtcp2_ksl_begin(a1);
    return *(_QWORD *)(*(_QWORD *)(v3 + 272) + v4 * *(unsigned __int16 *)(v3 + 284));
  }
  return result;
}
