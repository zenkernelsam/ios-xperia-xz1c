// _nghttp3_frame_write_priority_update @ 0x100464628
__int64 __fastcall nghttp3_frame_write_priority_update(_BYTE *a1, unsigned __int64 *a2, unsigned __int64 a3)
{
  _BYTE *v5; // x0
  _BYTE *v6; // x0
  __int64 result; // x0
  unsigned __int64 v8; // x2

  v5 = (_BYTE *)nghttp3_put_uvarint(a1, *a2);
  v6 = (_BYTE *)nghttp3_put_uvarint(v5, a3);
  result = nghttp3_put_uvarint(v6, a2[1]);
  v8 = a2[3];
  if ( v8 )
    return nghttp3_cpymem(result, a2[2], v8);
  return result;
}
