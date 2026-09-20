// _nghttp2_buf_reserve @ 0x10045306c
__int64 __fastcall nghttp2_buf_reserve(__int64 *a1, unsigned __int64 a2, __int64 a3)
{
  unsigned __int64 v3; // x9
  __int64 v5; // x20
  __int64 v6; // x0
  __int64 v7; // x8
  __int64 v9; // x9
  __int64 v10; // x11

  v3 = a1[1] - *a1;
  if ( v3 >= a2 )
    return 0;
  if ( a2 <= 2 * v3 )
    v5 = 2 * v3;
  else
    v5 = a2;
  v6 = nghttp2_mem_realloc(a3, *a1, v5);
  if ( !v6 )
    return 4294966395LL;
  v7 = v6;
  v9 = *a1;
  v10 = v7 + a1[3] - *a1;
  a1[2] = v7 + a1[2] - *a1;
  a1[3] = v10;
  a1[4] = v7 + a1[4] - v9;
  *a1 = v7;
  a1[1] = v7 + v5;
  return 0;
}
