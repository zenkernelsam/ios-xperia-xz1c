// _nghttp3_frame_write_settings @ 0x10046448c
_BYTE *__fastcall nghttp3_frame_write_settings(_BYTE *a1, unsigned __int64 *a2, unsigned __int64 a3)
{
  _BYTE *v5; // x0
  _BYTE *result; // x0
  __int64 v7; // x20
  unsigned __int64 v8; // x21
  _BYTE *v9; // x0

  v5 = (_BYTE *)nghttp3_put_uvarint(a1, *a2);
  result = (_BYTE *)nghttp3_put_uvarint(v5, a3);
  if ( a2[1] )
  {
    v7 = 0;
    v8 = 0;
    do
    {
      v9 = (_BYTE *)nghttp3_put_uvarint(result, *(_QWORD *)(a2[2] + v7));
      result = (_BYTE *)nghttp3_put_uvarint(v9, *(_QWORD *)(a2[2] + v7 + 8));
      ++v8;
      v7 += 16;
    }
    while ( v8 < a2[1] );
  }
  return result;
}
