// _VLESS_VISION_is_direct_read @ 0x1004cf5e4
__int64 __fastcall VLESS_VISION_is_direct_read(__int64 result)
{
  if ( result )
    return *(unsigned int *)(result + 40);
  return result;
}
