// _VLESS_VISION_is_pending_direct_write @ 0x1004cf5fc
__int64 __fastcall VLESS_VISION_is_pending_direct_write(__int64 result)
{
  if ( result )
    return *(unsigned int *)(result + 64);
  return result;
}
