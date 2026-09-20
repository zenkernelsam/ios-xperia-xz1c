// _nghttp2_submit_ping @ 0x10045fc38
__int64 __fastcall nghttp2_submit_ping(__int64 a1, char a2, __int64 a3)
{
  return nghttp2_session_add_ping(a1, a2 & 1, a3);
}
