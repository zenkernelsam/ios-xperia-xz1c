// _VLESS_VISION_is_write_passthrough @ 0x1004cf62c
_DWORD *__fastcall VLESS_VISION_is_write_passthrough(_DWORD *result)
{
  if ( result )
  {
    if ( result[14] || result[15] )
      return 0;
    else
      return (_DWORD *)(result[16] == 0);
  }
  return result;
}
