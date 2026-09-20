// _nghttp3_gaptr_free @ 0x1004648d8
__int64 __fastcall nghttp3_gaptr_free(__int64 result)
{
  if ( result )
    return nghttp3_ksl_free();
  return result;
}
