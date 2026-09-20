// _nghttp2_frame_settings_init @ 0x10045377c
__int64 __fastcall nghttp2_frame_settings_init(__int64 result, char a2, __int64 a3, __int64 a4)
{
  *(_QWORD *)result = 6 * a4;
  *(_DWORD *)(result + 8) = 0;
  *(_BYTE *)(result + 12) = 4;
  *(_BYTE *)(result + 13) = a2;
  *(_BYTE *)(result + 14) = 0;
  *(_QWORD *)(result + 16) = a4;
  *(_QWORD *)(result + 24) = a3;
  return result;
}
