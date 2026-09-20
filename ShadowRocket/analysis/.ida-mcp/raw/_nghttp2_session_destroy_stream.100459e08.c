// _nghttp2_session_destroy_stream @ 0x100459e08 size=0x50
__int64 __fastcall nghttp2_session_destroy_stream(__int64 a1, __int64 a2)
{
  if ( *(_BYTE *)(a2 + 118) )
    sub_100459E58(a1, a2);
  nghttp2_map_remove(a1, *(unsigned int *)(a2 + 80));
  nghttp2_stream_free(a2);
  return nghttp2_mem_free(a1 + 2376, a2);
}