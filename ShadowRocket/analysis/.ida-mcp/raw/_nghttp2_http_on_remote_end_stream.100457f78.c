// _nghttp2_http_on_remote_end_stream @ 0x100457f78
__int64 __fastcall nghttp2_http_on_remote_end_stream(__int64 a1)
{
  __int64 v1; // x8

  if ( (*(_BYTE *)(a1 + 113) & 0x40) == 0 && ((v1 = *(_QWORD *)(a1 + 16), v1 == -1) || v1 == *(_QWORD *)(a1 + 24)) )
    return 0;
  else
    return 0xFFFFFFFFLL;
}
