// _nghttp3_rcbuf_new @ 0x10046c288
__int64 __fastcall nghttp3_rcbuf_new(__int64 *a1, __int64 a2, __int64 a3)
{
  __int64 v6; // x0
  _QWORD *v7; // x8
  __int64 v9; // x8

  v6 = nghttp3_mem_malloc(a3, a2 + 32);
  if ( !v6 )
    return 4294966395LL;
  v7 = (_QWORD *)v6;
  *a1 = (__int64)v7;
  *v7 = a3;
  *(_QWORD *)(*a1 + 8) = v7 + 4;
  v9 = *a1;
  *(_QWORD *)(v9 + 16) = a2;
  *(_DWORD *)(v9 + 24) = 1;
  return 0;
}
