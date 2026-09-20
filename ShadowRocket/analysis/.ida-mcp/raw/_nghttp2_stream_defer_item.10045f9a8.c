// _nghttp2_stream_defer_item @ 0x10045f9a8
__int64 __fastcall nghttp2_stream_defer_item(__int64 result, __int64 a2)
{
  if ( !*(_QWORD *)(result + 64) )
    sub_100525968(result, a2);
  *(_BYTE *)(result + 116) |= a2;
  return result;
}
