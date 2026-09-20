// _VLESS_STREAM_get_error_string @ 0x1004cc3fc
const char *__fastcall VLESS_STREAM_get_error_string(__int64 a1)
{
  if ( a1 )
    return VLESS_STREAM_error_string(*(_DWORD *)(a1 + 48));
  else
    return VLESS_STREAM_error_string(0xFFFFFFFF);
}
