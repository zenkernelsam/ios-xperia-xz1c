// _nghttp3_typed_buf_shared_init @ 0x100460ed0
__n128 __fastcall nghttp3_typed_buf_shared_init(__int64 a1, __int64 a2)
{
  __n128 result; // q0
  __int128 v3; // q1
  __int64 v4; // x8

  result = *(__n128 *)a2;
  v3 = *(_OWORD *)(a2 + 16);
  *(_OWORD *)a1 = *(_OWORD *)a2;
  *(_OWORD *)(a1 + 16) = v3;
  *(_DWORD *)(a1 + 32) = 1;
  v4 = *(_QWORD *)(a1 + 24);
  *(_QWORD *)(a1 + 16) = v4;
  *(_QWORD *)a1 = v4;
  return result;
}
