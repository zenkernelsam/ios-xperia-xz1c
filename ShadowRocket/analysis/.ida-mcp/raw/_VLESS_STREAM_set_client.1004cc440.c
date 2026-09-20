// _VLESS_STREAM_set_client @ 0x1004cc440
__int64 __fastcall VLESS_STREAM_set_client(__int64 result, int a2)
{
  if ( result )
  {
    *(_DWORD *)(result + 40) = *(_DWORD *)(result + 40) & 0xFFFFFF83 | (4 * (a2 != 0));
    result = *(_QWORD *)result;
    if ( result )
      return VLESS_VISION_set_client(result, (4 * (unsigned int)(a2 != 0)) >> 2);
  }
  return result;
}
