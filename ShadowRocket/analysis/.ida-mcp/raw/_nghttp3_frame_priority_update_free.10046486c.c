// _nghttp3_frame_priority_update_free @ 0x10046486c
__int64 __fastcall nghttp3_frame_priority_update_free(__int64 result, __int64 a2)
{
  if ( result )
    return nghttp3_mem_free(a2);
  return result;
}
