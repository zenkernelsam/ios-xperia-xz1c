// _nghttp3_frame_headers_free @ 0x100464854
__int64 __fastcall nghttp3_frame_headers_free(__int64 result, __int64 a2)
{
  if ( result )
    return nghttp3_mem_free(a2);
  return result;
}
