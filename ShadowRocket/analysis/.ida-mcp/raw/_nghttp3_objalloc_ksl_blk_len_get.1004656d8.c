// _nghttp3_objalloc_ksl_blk_len_get @ 0x1004656d8
__int64 __fastcall nghttp3_objalloc_ksl_blk_len_get(_QWORD *a1, unsigned __int64 a2)
{
  __int64 result; // x0
  __int64 v5; // [xsp+8h] [xbp-18h] BYREF

  result = nghttp3_opl_pop(a1 + 7);
  if ( !result )
  {
    if ( (unsigned int)nghttp3_balloc_get(a1, &v5, a2) )
      return 0;
    else
      return v5;
  }
  return result;
}
