// _nghttp3_frame_write_hd @ 0x100464438
__int64 __fastcall nghttp3_frame_write_hd(_BYTE *a1, unsigned __int64 a2, unsigned __int64 a3)
{
  _BYTE *v4; // x0

  v4 = (_BYTE *)nghttp3_put_uvarint(a1, a2);
  return nghttp3_put_uvarint(v4, a3);
}
