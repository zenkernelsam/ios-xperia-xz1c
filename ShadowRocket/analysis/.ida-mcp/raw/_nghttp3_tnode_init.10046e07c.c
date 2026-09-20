// _nghttp3_tnode_init @ 0x10046e07c
__int64 __fastcall nghttp3_tnode_init(__int64 result, __int64 a2)
{
  *(_QWORD *)result = -1;
  *(_QWORD *)(result + 8) = a2;
  *(_QWORD *)(result + 16) = 0;
  *(_DWORD *)(result + 24) = 3;
  *(_BYTE *)(result + 28) = 0;
  return result;
}
