// _nghttp2_frame_trail_padlen @ 0x100453860
__int64 __fastcall nghttp2_frame_trail_padlen(__int64 a1, __int64 a2)
{
  if ( a2 )
    return a2 - (((unsigned __int64)*(unsigned __int8 *)(a1 + 13) >> 3) & 1);
  else
    return 0;
}
