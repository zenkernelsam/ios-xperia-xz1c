// _VLESS_VISION_set_is_tls @ 0x1004cee18
__int64 __fastcall VLESS_VISION_set_is_tls(__int64 result, int a2)
{
  if ( result )
    *(_DWORD *)(result + 76) = a2;
  return result;
}
