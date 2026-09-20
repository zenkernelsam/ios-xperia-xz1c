// _nghttp2_frame_pack_frame_hd @ 0x100453658
__int64 __fastcall nghttp2_frame_pack_frame_hd(__int64 a1, __int64 a2)
{
  nghttp2_put_uint32be(a1, (unsigned int)(*(_DWORD *)a2 << 8));
  *(_BYTE *)(a1 + 3) = *(_BYTE *)(a2 + 12);
  *(_BYTE *)(a1 + 4) = *(_BYTE *)(a2 + 13);
  return nghttp2_put_uint32be(a1 + 5, *(unsigned int *)(a2 + 8));
}
