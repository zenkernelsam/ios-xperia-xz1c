// _ngtcp2_balloc_free @ 0x10046f690
__int64 __fastcall ngtcp2_balloc_free(__int64 result)
{
  if ( result )
    return ngtcp2_balloc_clear();
  return result;
}
