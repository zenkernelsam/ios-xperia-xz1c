// _ngtcp2_strm_shutdown @ 0x1004978e8
__int64 __fastcall ngtcp2_strm_shutdown(__int64 result, char a2)
{
  *(_DWORD *)(result + 200) |= a2 & 3;
  return result;
}
