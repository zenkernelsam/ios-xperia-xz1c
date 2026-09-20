// _ngtcp2_pq_free @ 0x100491438
__int64 *__fastcall ngtcp2_pq_free(__int64 *result)
{
  if ( result )
    return (__int64 *)ngtcp2_mem_free(result[1], *result);
  return result;
}
