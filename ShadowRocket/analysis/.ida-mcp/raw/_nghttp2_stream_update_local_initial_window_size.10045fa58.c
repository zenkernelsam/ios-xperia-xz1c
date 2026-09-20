// _nghttp2_stream_update_local_initial_window_size @ 0x10045fa58
__int64 __fastcall nghttp2_stream_update_local_initial_window_size(__int64 a1, int a2, int a3)
{
  __int64 v3; // x9

  v3 = *(int *)(a1 + 100) - (__int64)a3 + a2;
  if ( v3 != (int)v3 )
    return 0xFFFFFFFFLL;
  *(_DWORD *)(a1 + 100) = v3;
  return 0;
}
