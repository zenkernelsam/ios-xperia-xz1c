// _nghttp2_frame_priority_len @ 0x1004538f4
__int64 __fastcall nghttp2_frame_priority_len(char a1)
{
  if ( (a1 & 0x20) != 0 )
    return 5;
  else
    return 0;
}
