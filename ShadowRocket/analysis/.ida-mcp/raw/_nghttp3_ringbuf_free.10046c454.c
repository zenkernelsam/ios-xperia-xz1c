// _nghttp3_ringbuf_free @ 0x10046c454
__int64 *__fastcall nghttp3_ringbuf_free(__int64 *result)
{
  if ( result )
    return (__int64 *)nghttp3_mem_free(result[1], *result);
  return result;
}
