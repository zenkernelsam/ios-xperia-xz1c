// _nghttp3_map_free @ 0x100466690
__int64 __fastcall nghttp3_map_free(__int64 result)
{
  if ( result )
    return nghttp3_mem_free(*(_QWORD *)(result + 24));
  return result;
}
