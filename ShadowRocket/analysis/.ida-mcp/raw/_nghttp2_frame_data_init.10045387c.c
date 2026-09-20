// _nghttp2_frame_data_init @ 0x10045387c
__int64 __fastcall nghttp2_frame_data_init(__int64 result, char a2, int a3)
{
  *(_QWORD *)result = 0;
  *(_DWORD *)(result + 8) = a3;
  *(_BYTE *)(result + 12) = 0;
  *(_BYTE *)(result + 13) = a2;
  *(_BYTE *)(result + 14) = 0;
  *(_QWORD *)(result + 16) = 0;
  return result;
}
