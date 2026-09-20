// _VLESS_VISION_is_direct_write @ 0x1004cf5f0
__int64 __fastcall VLESS_VISION_is_direct_write(__int64 result)
{
  if ( result )
    return *(unsigned int *)(result + 60);
  return result;
}
