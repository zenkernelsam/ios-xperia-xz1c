// _nghttp2_rcbuf_new @ 0x100458cb4
__int64 __fastcall nghttp2_rcbuf_new(__int64 *a1, __int64 a2, _QWORD *a3)
{
  __int64 v6; // x0
  __int64 v7; // x8
  __int64 v9; // x10

  v6 = nghttp2_mem_malloc((__int64)a3, a2 + 40);
  if ( !v6 )
    return 4294966395LL;
  v7 = v6;
  *a1 = v7;
  v9 = a3[2];
  *(_QWORD *)v7 = *a3;
  *(_QWORD *)(v7 + 8) = v9;
  *(_QWORD *)(v7 + 16) = v7 + 40;
  *(_QWORD *)(v7 + 24) = a2;
  *(_DWORD *)(v7 + 32) = 1;
  return 0;
}
