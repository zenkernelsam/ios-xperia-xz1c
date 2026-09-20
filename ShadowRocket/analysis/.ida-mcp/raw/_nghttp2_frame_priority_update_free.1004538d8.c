// _nghttp2_frame_priority_update_free @ 0x1004538d8
__int64 __fastcall nghttp2_frame_priority_update_free(__int64 result, __int64 a2)
{
  __int64 v2; // x8

  v2 = *(_QWORD *)(result + 16);
  if ( v2 )
    return nghttp2_mem_free(a2, *(_QWORD *)(v2 + 8));
  return result;
}
