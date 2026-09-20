// _nghttp3_idtr_free @ 0x100465680
__int64 __fastcall nghttp3_idtr_free(__int64 result)
{
  if ( result )
    return nghttp3_gaptr_free(result);
  return result;
}
