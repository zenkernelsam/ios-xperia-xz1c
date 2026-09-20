// _nghttp2_submit_settings @ 0x10045fc5c
__int64 __fastcall nghttp2_submit_settings(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  return nghttp2_session_add_settings(a1, 0, a3, a4);
}
