// _nghttp3_frame_write_goaway @ 0x1004645ac
__int64 __fastcall nghttp3_frame_write_goaway(_BYTE *a1, unsigned __int64 *a2, unsigned __int64 a3)
{
  _BYTE *v5; // x0
  _BYTE *v6; // x0

  v5 = (_BYTE *)nghttp3_put_uvarint(a1, *a2);
  v6 = (_BYTE *)nghttp3_put_uvarint(v5, a3);
  return nghttp3_put_uvarint(v6, a2[1]);
}
