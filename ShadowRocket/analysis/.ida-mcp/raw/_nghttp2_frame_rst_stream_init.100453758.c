// _nghttp2_frame_rst_stream_init @ 0x100453758
__int64 __fastcall nghttp2_frame_rst_stream_init(__int64 result, int a2, int a3)
{
  *(_QWORD *)result = 4;
  *(_DWORD *)(result + 8) = a2;
  *(_WORD *)(result + 12) = 3;
  *(_BYTE *)(result + 14) = 0;
  *(_DWORD *)(result + 16) = a3;
  return result;
}
