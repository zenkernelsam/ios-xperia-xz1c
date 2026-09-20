// _ngtcp2_dcidtr_retire_inactive_dcid_prior_to @ 0x100486e30
__int64 __fastcall ngtcp2_dcidtr_retire_inactive_dcid_prior_to(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 result; // x0

  result = sub_100486E9C(a1, a1 + 1648, a2, a3, a4);
  if ( !(_DWORD)result )
    return sub_100486E9C(a1, a1, a2, a3, a4);
  return result;
}
