// _VLESS_VISION_is_read_passthrough @ 0x1004cf608
bool __fastcall VLESS_VISION_is_read_passthrough(_BOOL8 result)
{
  if ( result )
    return !*(_DWORD *)(result + 24) && *(_DWORD *)(result + 40) == 0;
  return result;
}
