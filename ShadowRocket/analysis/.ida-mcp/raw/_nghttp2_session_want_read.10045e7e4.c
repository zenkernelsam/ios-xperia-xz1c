// _nghttp2_session_want_read @ 0x10045e7e4 size=0x58
bool __fastcall nghttp2_session_want_read(__int64 a1)
{
  if ( (*(_BYTE *)(a1 + 2740) & 2) != 0 )
    return 0;
  if ( nghttp2_map_size() == *(_QWORD *)(a1 + 2544) + *(_QWORD *)(a1 + 2536) )
    return (*(_BYTE *)(a1 + 2740) & 0xC) == 0;
  return 1;
}