// _nghttp2_http2_strerror @ 0x100457604
const char *__fastcall nghttp2_http2_strerror(unsigned int a1)
{
  if ( a1 > 0xD )
    return "unknown";
  else
    return off_100734688[a1];
}
