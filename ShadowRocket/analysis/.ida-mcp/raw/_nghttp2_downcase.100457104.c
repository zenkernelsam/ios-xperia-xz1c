// _nghttp2_downcase @ 0x100457104
_BYTE *__fastcall nghttp2_downcase(_BYTE *result, __int64 a2)
{
  for ( ; a2; --a2 )
  {
    *result = nghttp2_downcase_tbl[(unsigned __int8)*result];
    ++result;
  }
  return result;
}
