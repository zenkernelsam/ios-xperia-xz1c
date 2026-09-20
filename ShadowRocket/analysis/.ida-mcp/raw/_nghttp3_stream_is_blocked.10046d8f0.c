// _nghttp3_stream_is_blocked @ 0x10046d8f0
bool __fastcall nghttp3_stream_is_blocked(__int64 a1)
{
  return (*(_WORD *)(a1 + 640) & 0x106) != 0;
}
