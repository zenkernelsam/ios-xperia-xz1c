// _nghttp2_stream_update_remote_initial_window_size @ 0x10045fa2c
__int64 __fastcall nghttp2_stream_update_remote_initial_window_size(__int64 a1, int a2, int a3)
{
  __int64 v3; // x9

  v3 = *(int *)(a1 + 84) - (__int64)a3 + a2;
  if ( v3 != (int)v3 )
    return 0xFFFFFFFFLL;
  *(_DWORD *)(a1 + 84) = v3;
  return 0;
}
