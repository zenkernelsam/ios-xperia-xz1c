// _VLESS_STREAM_set_enable_xtls @ 0x1004cc410
__int64 __fastcall VLESS_STREAM_set_enable_xtls(__int64 result, int a2)
{
  bool v2; // zf
  _BOOL8 v3; // x1
  unsigned int v4; // w8

  if ( result )
  {
    v2 = a2 == 0;
    v3 = a2 != 0;
    v4 = *(_DWORD *)(result + 40) & 0xFFFFFF86;
    if ( !v2 )
      ++v4;
    *(_DWORD *)(result + 40) = v4;
    result = *(_QWORD *)result;
    if ( result )
      return VLESS_VISION_set_enable_xtls(result, v3);
  }
  return result;
}
