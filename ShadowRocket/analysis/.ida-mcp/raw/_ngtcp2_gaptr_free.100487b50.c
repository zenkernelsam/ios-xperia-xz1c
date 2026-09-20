// _ngtcp2_gaptr_free @ 0x100487b50
__int64 __fastcall ngtcp2_gaptr_free(__int64 result)
{
  if ( result )
    return ngtcp2_ksl_free(result);
  return result;
}
