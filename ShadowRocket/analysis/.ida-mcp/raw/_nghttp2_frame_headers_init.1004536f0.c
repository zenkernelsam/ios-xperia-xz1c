// _nghttp2_frame_headers_init @ 0x1004536f0
__int64 __fastcall nghttp2_frame_headers_init(
        __int64 result,
        char a2,
        int a3,
        int a4,
        __int64 *a5,
        __int64 a6,
        __int64 a7)
{
  __int64 v7; // x8

  *(_QWORD *)result = 0;
  *(_DWORD *)(result + 8) = a3;
  *(_BYTE *)(result + 12) = 1;
  *(_BYTE *)(result + 13) = a2;
  *(_BYTE *)(result + 14) = 0;
  *(_QWORD *)(result + 16) = 0;
  *(_QWORD *)(result + 40) = a6;
  *(_QWORD *)(result + 48) = a7;
  *(_DWORD *)(result + 56) = a4;
  if ( !a5 )
    return nghttp2_priority_spec_default_init(result + 24);
  v7 = *a5;
  *(_DWORD *)(result + 32) = *((_DWORD *)a5 + 2);
  *(_QWORD *)(result + 24) = v7;
  return result;
}
