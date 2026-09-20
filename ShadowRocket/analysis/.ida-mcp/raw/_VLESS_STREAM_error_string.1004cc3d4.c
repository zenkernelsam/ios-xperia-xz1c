// _VLESS_STREAM_error_string @ 0x1004cc3d4
const char *__fastcall VLESS_STREAM_error_string(unsigned int a1)
{
  if ( a1 != 0 && a1 < 0xFFFFFFF7 )
    return "unknown error";
  else
    return off_100734E00[a1 + 9];
}
