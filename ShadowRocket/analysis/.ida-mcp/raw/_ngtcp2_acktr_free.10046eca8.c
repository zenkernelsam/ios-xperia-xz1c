// _ngtcp2_acktr_free @ 0x10046eca8
__int64 __fastcall ngtcp2_acktr_free(__int64 result)
{
  if ( result )
    return ngtcp2_ksl_free(result + 560);
  return result;
}
