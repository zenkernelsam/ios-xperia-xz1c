// _ngtcp2_pv_del @ 0x1004916c0
__int64 *__fastcall ngtcp2_pv_del(__int64 *result)
{
  if ( result )
    return (__int64 *)ngtcp2_mem_free(*result, (__int64)result);
  return result;
}
