// _nghttp2_frame_pack_priority_spec @ 0x1004539c8
__int64 __fastcall nghttp2_frame_pack_priority_spec(_BYTE *a1, unsigned int *a2)
{
  __int64 result; // x0

  result = nghttp2_put_uint32be(a1, *a2);
  if ( *((_BYTE *)a2 + 8) )
    *a1 |= 0x80u;
  a1[4] = *((_BYTE *)a2 + 4) - 1;
  return result;
}
