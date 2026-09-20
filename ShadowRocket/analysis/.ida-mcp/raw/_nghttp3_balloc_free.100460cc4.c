// _nghttp3_balloc_free @ 0x100460cc4
__int64 __fastcall nghttp3_balloc_free(__int64 result)
{
  if ( result )
    return nghttp3_balloc_clear();
  return result;
}
