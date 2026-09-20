// _nghttp2_rcbuf_new2 @ 0x100458d20
__int64 __fastcall nghttp2_rcbuf_new2(__int64 *a1, const void *a2, size_t a3, _QWORD *a4)
{
  __int64 v7; // x21
  __int64 v8; // x8

  v7 = nghttp2_rcbuf_new(a1, a3 + 1, a4);
  if ( !(_DWORD)v7 )
  {
    v8 = *a1;
    *(_QWORD *)(v8 + 24) = a3;
    *nghttp2_cpymem(*(char **)(v8 + 16), a2, a3) = 0;
  }
  return v7;
}
