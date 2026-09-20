// _nghttp2_extpri_to_uint8 @ 0x100453634
__int64 __fastcall nghttp2_extpri_to_uint8(unsigned __int8 *a1)
{
  return ((*((_DWORD *)a1 + 1) & 1) << 7) | (unsigned int)*a1;
}
