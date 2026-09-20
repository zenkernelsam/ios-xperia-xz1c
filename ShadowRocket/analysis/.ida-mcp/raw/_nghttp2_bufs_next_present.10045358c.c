// _nghttp2_bufs_next_present @ 0x10045358c
bool __fastcall nghttp2_bufs_next_present(__int64 a1)
{
  __int64 v1; // x8

  v1 = **(_QWORD **)(a1 + 8);
  return v1 && *(_QWORD *)(v1 + 32) != *(_QWORD *)(v1 + 24);
}
