// _nghttp2_rcbuf_incref @ 0x100458d80
__int64 __fastcall nghttp2_rcbuf_incref(__int64 result)
{
  int v1; // w8

  v1 = *(_DWORD *)(result + 32);
  if ( v1 != -1 )
    *(_DWORD *)(result + 32) = v1 + 1;
  return result;
}
