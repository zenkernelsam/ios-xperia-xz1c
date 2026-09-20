// _nghttp3_rcbuf_incref @ 0x10046c37c
__int64 __fastcall nghttp3_rcbuf_incref(__int64 result)
{
  int v1; // w8

  v1 = *(_DWORD *)(result + 24);
  if ( v1 != -1 )
    *(_DWORD *)(result + 24) = v1 + 1;
  return result;
}
