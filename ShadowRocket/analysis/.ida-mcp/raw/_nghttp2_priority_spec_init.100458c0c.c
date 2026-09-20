// _nghttp2_priority_spec_init @ 0x100458c0c
__int64 __fastcall nghttp2_priority_spec_init(__int64 result, int a2, int a3, int a4)
{
  *(_DWORD *)result = a2;
  *(_DWORD *)(result + 4) = a3;
  *(_BYTE *)(result + 8) = a4 != 0;
  return result;
}
