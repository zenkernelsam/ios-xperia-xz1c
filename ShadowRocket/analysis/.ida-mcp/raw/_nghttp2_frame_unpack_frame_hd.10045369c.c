// _nghttp2_frame_unpack_frame_hd @ 0x10045369c
__int64 __fastcall nghttp2_frame_unpack_frame_hd(__int64 a1, __int64 a2)
{
  __int64 v4; // x21
  __int64 result; // x0
  __int16 v6; // w8

  v4 = (unsigned int)nghttp2_get_uint32(a2) >> 8;
  result = nghttp2_get_uint32(a2 + 5);
  v6 = *(_WORD *)(a2 + 3);
  *(_QWORD *)a1 = v4;
  *(_DWORD *)(a1 + 8) = result & 0x7FFFFFFF;
  *(_WORD *)(a1 + 12) = v6;
  *(_BYTE *)(a1 + 14) = 0;
  return result;
}
