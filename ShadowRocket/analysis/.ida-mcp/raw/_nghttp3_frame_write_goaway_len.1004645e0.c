// _nghttp3_frame_write_goaway_len @ 0x1004645e0
__int64 __fastcall nghttp3_frame_write_goaway_len(unsigned __int64 *a1, __int64 a2)
{
  unsigned __int64 v3; // x20
  __int64 v4; // x1
  __int64 v5; // x19
  __int64 v6; // x1

  v3 = nghttp3_put_uvarintlen(*(_QWORD *)(a2 + 8), a2);
  *a1 = v3;
  v5 = nghttp3_put_uvarintlen(7u, v4);
  return v5 + v3 + nghttp3_put_uvarintlen(v3, v6);
}
