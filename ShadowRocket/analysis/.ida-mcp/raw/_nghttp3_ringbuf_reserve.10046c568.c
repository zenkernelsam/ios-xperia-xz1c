// _nghttp3_ringbuf_reserve @ 0x10046c568
__int64 __fastcall nghttp3_ringbuf_reserve(__int64 *a1, unsigned __int64 a2)
{
  char *v4; // x0
  char *v5; // x21
  __int64 v6; // x8
  __int64 v7; // x9
  __int64 v8; // x10
  unsigned __int64 v9; // x12
  const void *v10; // x1
  __int64 v11; // x9
  __int64 v12; // x8
  size_t v13; // x2

  if ( a1[2] >= a2 )
    return 0;
  if ( (a2 & (a2 - 1)) != 0 )
    sub_100527290();
  v4 = (char *)nghttp3_mem_malloc(a1[1], a1[3] * a2);
  if ( !v4 )
    return 4294966395LL;
  v5 = v4;
  if ( *a1 )
  {
    v6 = a1[4];
    v7 = a1[5];
    v9 = a1[2];
    v8 = a1[3];
    v10 = (const void *)(*a1 + v8 * v6);
    if ( v7 + v6 <= v9 )
    {
      v13 = v8 * v7;
    }
    else
    {
      memcpy(v4, v10, v8 * (v9 - v6));
      v11 = a1[3];
      v12 = a1[2] - a1[4];
      v4 = &v5[v12 * v11];
      v10 = (const void *)*a1;
      v13 = (a1[5] - v12) * v11;
    }
    memcpy(v4, v10, v13);
    a1[4] = 0;
    nghttp3_mem_free(a1[1], *a1);
  }
  *a1 = (__int64)v5;
  a1[2] = a2;
  return 0;
}
