// _ngtcp2_dcid_set_token @ 0x10047294c
__n128 __fastcall ngtcp2_dcid_set_token(__int64 a1, __n128 *a2)
{
  __n128 result; // q0

  if ( !a2 )
    sub_100527B00(a1, 0);
  *(_BYTE *)(a1 + 176) |= 2u;
  result = *a2;
  *(__n128 *)(a1 + 177) = *a2;
  return result;
}
