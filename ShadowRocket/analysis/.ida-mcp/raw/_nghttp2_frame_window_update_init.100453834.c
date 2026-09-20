// _nghttp2_frame_window_update_init @ 0x100453834
__int64 __fastcall nghttp2_frame_window_update_init(__int64 result, char a2, int a3, int a4)
{
  *(_QWORD *)result = 4;
  *(_DWORD *)(result + 8) = a3;
  *(_BYTE *)(result + 12) = 8;
  *(_BYTE *)(result + 13) = a2;
  *(_BYTE *)(result + 14) = 0;
  *(_DWORD *)(result + 16) = a4;
  *(_BYTE *)(result + 20) = 0;
  return result;
}
