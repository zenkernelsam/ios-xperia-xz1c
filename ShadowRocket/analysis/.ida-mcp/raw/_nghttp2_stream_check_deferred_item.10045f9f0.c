// _nghttp2_stream_check_deferred_item @ 0x10045f9f0
bool __fastcall nghttp2_stream_check_deferred_item(__int64 a1)
{
  return *(_QWORD *)(a1 + 64) && (*(_BYTE *)(a1 + 116) & 0xC) != 0;
}
