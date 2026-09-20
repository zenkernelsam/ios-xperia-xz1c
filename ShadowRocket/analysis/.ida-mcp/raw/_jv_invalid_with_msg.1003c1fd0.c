// _jv_invalid_with_msg @ 0x1003c1fd0
__int64 __fastcall jv_invalid_with_msg(__int64 a1, __int64 a2)
{
  __int64 v4; // x0

  v4 = jv_mem_alloc(24);
  *(_DWORD *)v4 = 1;
  *(_QWORD *)(v4 + 8) = a1;
  *(_QWORD *)(v4 + 16) = a2;
  return 128;
}
