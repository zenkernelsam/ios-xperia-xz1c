// _nghttp3_ksl_free @ 0x1004657a4
__int64 __fastcall nghttp3_ksl_free(__int64 result)
{
  if ( result )
  {
    if ( *(_QWORD *)(result + 64) )
      return nghttp3_objalloc_free(result);
  }
  return result;
}
