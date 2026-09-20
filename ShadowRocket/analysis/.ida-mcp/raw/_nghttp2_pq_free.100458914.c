// _nghttp2_pq_free @ 0x100458914
__int64 __fastcall nghttp2_pq_free(__int64 *a1)
{
  __int64 result; // x0

  result = nghttp2_mem_free(a1[1], *a1);
  *a1 = 0;
  return result;
}
