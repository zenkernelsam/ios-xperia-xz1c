// _VLESS_STREAM_new @ 0x1004cc268
_DWORD *VLESS_STREAM_new()
{
  _DWORD *result; // x0

  result = calloc(1u, 0xE8u);
  if ( result )
    result[10] = 512;
  return result;
}
