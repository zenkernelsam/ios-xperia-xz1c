// _nghttp2_frame_ping_init @ 0x1004537c4
__int64 __fastcall nghttp2_frame_ping_init(__int64 result, char a2, __int64 *a3)
{
  __int64 v3; // x8

  *(_QWORD *)result = 8;
  *(_DWORD *)(result + 8) = 0;
  *(_BYTE *)(result + 12) = 6;
  *(_BYTE *)(result + 13) = a2;
  *(_BYTE *)(result + 14) = 0;
  if ( a3 )
    v3 = *a3;
  else
    v3 = 0;
  *(_QWORD *)(result + 16) = v3;
  return result;
}
