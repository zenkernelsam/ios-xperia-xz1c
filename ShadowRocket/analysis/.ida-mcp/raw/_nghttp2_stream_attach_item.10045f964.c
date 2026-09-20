// _nghttp2_stream_attach_item @ 0x10045f964
__int64 __fastcall nghttp2_stream_attach_item(__int64 result, __int64 a2)
{
  if ( (*(_BYTE *)(result + 116) & 0xC) != 0 )
    sub_100525918();
  if ( *(_QWORD *)(result + 64) )
    sub_100525940();
  *(_QWORD *)(result + 64) = a2;
  return result;
}
