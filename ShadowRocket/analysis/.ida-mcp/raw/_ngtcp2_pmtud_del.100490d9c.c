// _ngtcp2_pmtud_del @ 0x100490d9c
__int64 *__fastcall ngtcp2_pmtud_del(__int64 *result)
{
  if ( result )
    return (__int64 *)ngtcp2_mem_free(*result, (__int64)result);
  return result;
}
