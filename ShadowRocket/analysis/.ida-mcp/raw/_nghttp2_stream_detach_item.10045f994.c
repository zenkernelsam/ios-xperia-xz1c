// _nghttp2_stream_detach_item @ 0x10045f994
__int64 __fastcall nghttp2_stream_detach_item(__int64 result)
{
  *(_QWORD *)(result + 64) = 0;
  *(_BYTE *)(result + 116) &= 0xF3u;
  return result;
}
