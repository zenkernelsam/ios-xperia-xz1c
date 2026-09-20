// _nghttp3_downcase @ 0x10046c7b8
_BYTE *__fastcall nghttp3_downcase(_BYTE *result, __int64 a2)
{
  for ( ; a2; --a2 )
  {
    *result = nghttp3_downcase_tbl[(unsigned __int8)*result];
    ++result;
  }
  return result;
}
