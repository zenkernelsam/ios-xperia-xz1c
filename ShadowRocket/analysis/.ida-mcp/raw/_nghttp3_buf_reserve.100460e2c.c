// _nghttp3_buf_reserve @ 0x100460e2c
__int64 __fastcall nghttp3_buf_reserve(__int64 *a1, unsigned __int64 a2, __int64 a3)
{
  __int64 v3; // x21
  __int64 v6; // x22
  __int64 v7; // x23
  __int64 v8; // x0
  __int64 v9; // x8

  v3 = *a1;
  if ( a1[1] - *a1 >= a2 )
    return 0;
  v6 = a1[2];
  v7 = a1[3];
  v8 = nghttp3_mem_realloc(a3, v3, a2);
  if ( !v8 )
    return 4294966395LL;
  v9 = v8;
  *a1 = v9;
  a1[1] = v9 + a2;
  a1[2] = v9 + v6 - v3;
  a1[3] = v9 + v7 - v3;
  return 0;
}
