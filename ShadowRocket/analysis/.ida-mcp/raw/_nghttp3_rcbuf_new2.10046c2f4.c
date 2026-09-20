// _nghttp3_rcbuf_new2 @ 0x10046c2f4
__int64 __fastcall nghttp3_rcbuf_new2(__int64 *a1, __int64 a2, __int64 a3, __int64 a4)
{
  _QWORD *v8; // x0
  __int64 v9; // x8
  _BYTE *v10; // x0
  __int64 v11; // x8

  v8 = (_QWORD *)nghttp3_mem_malloc(a4, a3 + 33);
  if ( !v8 )
    return 4294966395LL;
  *a1 = (__int64)v8;
  *v8 = a4;
  *(_QWORD *)(*a1 + 8) = v8 + 4;
  v9 = *a1;
  *(_DWORD *)(v9 + 24) = 1;
  *(_QWORD *)(v9 + 16) = a3;
  v10 = *(_BYTE **)(v9 + 8);
  if ( a3 )
    v10 = (_BYTE *)nghttp3_cpymem(v10, a2, a3);
  v11 = 0;
  *v10 = 0;
  return v11;
}
