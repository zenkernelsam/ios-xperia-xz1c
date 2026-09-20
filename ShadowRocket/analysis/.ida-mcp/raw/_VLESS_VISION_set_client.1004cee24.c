// _VLESS_VISION_set_client @ 0x1004cee24
_DWORD *__fastcall VLESS_VISION_set_client(_DWORD *result, int a2)
{
  if ( result )
  {
    result[22] = a2;
    result[5] = 1;
    result[17] = 1;
  }
  return result;
}
