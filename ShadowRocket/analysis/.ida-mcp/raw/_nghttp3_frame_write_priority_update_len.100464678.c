// _nghttp3_frame_write_priority_update_len @ 0x100464678
__int64 __fastcall nghttp3_frame_write_priority_update_len(unsigned __int64 *a1, unsigned __int64 *a2)
{
  unsigned __int64 v4; // x21
  __int64 v5; // x1
  __int64 v6; // x19
  __int64 v7; // x1

  v4 = a2[3] + nghttp3_put_uvarintlen(a2[1], (__int64)a2);
  *a1 = v4;
  v6 = nghttp3_put_uvarintlen(*a2, v5);
  return v6 + v4 + nghttp3_put_uvarintlen(v4, v7);
}
