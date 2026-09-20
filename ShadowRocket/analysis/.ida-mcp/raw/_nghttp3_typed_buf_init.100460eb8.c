// _nghttp3_typed_buf_init @ 0x100460eb8
__n128 __fastcall nghttp3_typed_buf_init(__int64 a1, __int64 a2, int a3)
{
  __n128 result; // q0
  __int128 v4; // q1

  result = *(__n128 *)a2;
  v4 = *(_OWORD *)(a2 + 16);
  *(_OWORD *)a1 = *(_OWORD *)a2;
  *(_OWORD *)(a1 + 16) = v4;
  *(_DWORD *)(a1 + 32) = a3;
  *(_QWORD *)a1 = *(_QWORD *)(a1 + 16);
  return result;
}
