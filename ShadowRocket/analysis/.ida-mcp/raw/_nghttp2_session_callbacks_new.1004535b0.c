// _nghttp2_session_callbacks_new @ 0x1004535b0 size=0x38
__int64 __fastcall nghttp2_session_callbacks_new(_QWORD *a1)
{
  void *v2; // x0

  v2 = calloc(1u, 0xE8u);
  *a1 = v2;
  if ( v2 )
    return 0;
  else
    return 4294966395LL;
}