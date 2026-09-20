// _nghttp2_frame_unpack_headers_payload @ 0x100453b5c
__int64 __fastcall nghttp2_frame_unpack_headers_payload(__int64 a1, unsigned __int8 *a2)
{
  __int64 result; // x0

  if ( (*(_BYTE *)(a1 + 13) & 0x20) != 0 )
    result = nghttp2_frame_unpack_priority_spec(a1 + 24, a2);
  else
    result = nghttp2_priority_spec_default_init(a1 + 24);
  *(_QWORD *)(a1 + 40) = 0;
  *(_QWORD *)(a1 + 48) = 0;
  return result;
}
