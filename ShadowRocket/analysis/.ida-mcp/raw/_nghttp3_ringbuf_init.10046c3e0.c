// _nghttp3_ringbuf_init @ 0x10046c3e0
__int64 __fastcall nghttp3_ringbuf_init(__int64 *a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v8; // x0

  if ( a2 )
  {
    if ( (a2 & (a2 - 1)) != 0 )
      sub_100527218();
    v8 = nghttp3_mem_malloc(a4, a3 * a2);
    *a1 = v8;
    if ( !v8 )
      return 4294966395LL;
  }
  else
  {
    *a1 = 0;
  }
  a1[1] = a4;
  a1[2] = a2;
  a1[4] = 0;
  a1[5] = 0;
  a1[3] = a3;
  return 0;
}
