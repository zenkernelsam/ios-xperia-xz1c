// _nghttp2_get_uint16 @ 0x1004570e8
__int64 __fastcall nghttp2_get_uint16(unsigned __int16 *a1)
{
  return bswap32(*a1) >> 16;
}
