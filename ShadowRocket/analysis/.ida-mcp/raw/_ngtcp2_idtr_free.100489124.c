// _ngtcp2_idtr_free @ 0x100489124
__int64 __fastcall ngtcp2_idtr_free(__int64 result)
{
  if ( result )
    return ngtcp2_gaptr_free(result);
  return result;
}
