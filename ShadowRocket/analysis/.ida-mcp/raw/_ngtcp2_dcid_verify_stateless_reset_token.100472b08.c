// _ngtcp2_dcid_verify_stateless_reset_token @ 0x100472b08
__int64 __fastcall ngtcp2_dcid_verify_stateless_reset_token(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v5; // x19

  if ( !(unsigned int)ngtcp2_path_eq(a1 + 40) )
    return 4294967095LL;
  v5 = 4294967095LL;
  if ( (*(_BYTE *)(a1 + 176) & 2) != 0 )
  {
    if ( (unsigned int)ngtcp2_cmemeq(a1 + 177, a3, 16) )
      return 0;
    else
      return 4294967095LL;
  }
  return v5;
}
