// _nghttp3_stream_require_schedule @ 0x10046d904
bool __fastcall nghttp3_stream_require_schedule(__int64 a1)
{
  unsigned __int64 v1; // x8

  v1 = *(_QWORD *)(a1 + 208);
  if ( v1 && *(_QWORD *)(a1 + 472) < v1 && (*(_WORD *)(a1 + 640) & 0x102) == 0 )
    return 1;
  if ( *(_QWORD *)(a1 + 112) )
    return (*(_WORD *)(a1 + 640) & 4) == 0;
  return 0;
}
