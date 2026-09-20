// _nghttp3_frame_write_hd_len @ 0x10046445c
__int64 __fastcall nghttp3_frame_write_hd_len(unsigned __int64 a1, unsigned __int64 a2)
{
  __int64 v3; // x20
  __int64 v4; // x1

  v3 = nghttp3_put_uvarintlen(a1, a2);
  return nghttp3_put_uvarintlen(a2, v4) + v3;
}
