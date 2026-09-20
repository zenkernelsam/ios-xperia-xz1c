// _nghttp3_objalloc_stream_get @ 0x10046c7dc
_QWORD *__fastcall nghttp3_objalloc_stream_get(__int64 a1)
{
  _QWORD *result; // x0
  __int64 v3; // [xsp+8h] [xbp-18h] BYREF

  result = nghttp3_opl_pop((_QWORD **)(a1 + 56));
  if ( !result )
  {
    if ( (unsigned int)nghttp3_balloc_get((_QWORD *)a1, &v3, 0x288u) )
      return 0;
    else
      return (_QWORD *)v3;
  }
  return result;
}
