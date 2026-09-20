// _nghttp2_frame_goaway_init @ 0x1004537fc
__int64 __fastcall nghttp2_frame_goaway_init(__int64 result, int a2, int a3, __int64 a4, __int64 a5)
{
  *(_QWORD *)result = a5 + 8;
  *(_DWORD *)(result + 8) = 0;
  *(_WORD *)(result + 12) = 7;
  *(_BYTE *)(result + 14) = 0;
  *(_DWORD *)(result + 16) = a2;
  *(_DWORD *)(result + 20) = a3;
  *(_QWORD *)(result + 24) = a4;
  *(_QWORD *)(result + 32) = a5;
  *(_BYTE *)(result + 40) = 0;
  return result;
}
