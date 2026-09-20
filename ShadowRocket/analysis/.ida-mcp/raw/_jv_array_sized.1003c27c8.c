// _jv_array_sized @ 0x1003c27c8
__int64 __fastcall jv_array_sized(unsigned int a1)
{
  __int64 v2; // x0

  v2 = jv_mem_alloc(16LL * a1 + 16);
  *(_QWORD *)v2 = 1;
  *(_DWORD *)(v2 + 8) = a1;
  return 134;
}
