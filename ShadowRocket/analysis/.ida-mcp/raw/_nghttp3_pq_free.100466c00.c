// _nghttp3_pq_free @ 0x100466c00
__int64 *__fastcall nghttp3_pq_free(__int64 *result)
{
  if ( result )
    return (__int64 *)nghttp3_mem_free(result[1], *result);
  return result;
}
