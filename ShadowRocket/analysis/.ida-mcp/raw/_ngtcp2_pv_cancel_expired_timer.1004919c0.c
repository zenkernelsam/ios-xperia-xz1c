// _ngtcp2_pv_cancel_expired_timer @ 0x1004919c0
unsigned __int64 __fastcall ngtcp2_pv_cancel_expired_timer(__int64 a1, unsigned __int64 a2)
{
  unsigned __int64 result; // x0

  result = ngtcp2_pv_next_expiry(a1);
  if ( result <= a2 )
    *(_BYTE *)(a1 + 696) |= 2u;
  return result;
}
