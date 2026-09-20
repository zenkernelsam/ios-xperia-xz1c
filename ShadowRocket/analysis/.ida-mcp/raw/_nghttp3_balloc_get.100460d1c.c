// _nghttp3_balloc_get @ 0x100460d1c
__int64 __fastcall nghttp3_balloc_get(_QWORD *a1, _QWORD *a2, unsigned __int64 a3)
{
  unsigned __int64 v6; // x0
  _QWORD *v7; // x0
  __int64 v8; // x8

  if ( a1[1] < a3 )
    sub_100525C60();
  v6 = nghttp3_buf_left(a1 + 3);
  if ( v6 < a3 )
  {
    v7 = (_QWORD *)nghttp3_mem_malloc(*a1, a1[1] + 16LL);
    if ( !v7 )
      return 4294966395LL;
    *v7 = a1[2];
    a1[2] = v7;
    v6 = nghttp3_buf_wrap_init(a1 + 3, ((unsigned __int64)v7 + 23) & 0xFFFFFFFFFFFFFFF0LL, a1[1]);
  }
  v8 = a1[6];
  if ( (v8 & 0xF) != 0 )
    sub_100525C38(v6);
  *a2 = v8;
  a1[6] += (a3 + 15) & 0xFFFFFFFFFFFFFFF0LL;
  return 0;
}
