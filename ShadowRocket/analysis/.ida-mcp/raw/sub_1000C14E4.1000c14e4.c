// sub_1000C14E4 @ 0x1000c14e4
size_t __fastcall sub_1000C14E4(__int64 a1, size_t a2)
{
  void *v4; // x0

  *(_QWORD *)(a1 + 32) = 0;
  *(_OWORD *)a1 = 0u;
  *(_OWORD *)(a1 + 16) = 0u;
  *(_DWORD *)a1 = 1;
  v4 = calloc(1u, a2);
  *(_QWORD *)(a1 + 8) = 0;
  *(_QWORD *)(a1 + 16) = 0;
  *(_QWORD *)(a1 + 24) = a2;
  *(_QWORD *)(a1 + 32) = v4;
  return a2;
}
