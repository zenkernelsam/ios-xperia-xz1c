// sub_1000C153C @ 0x1000c153c
void __fastcall sub_1000C153C(__int64 a1)
{
  void *v2; // x0

  if ( a1 && *(int *)a1 >= 1 )
  {
    *(_DWORD *)a1 = 0;
    *(_QWORD *)(a1 + 16) = 0;
    *(_QWORD *)(a1 + 24) = 0;
    v2 = *(void **)(a1 + 32);
    if ( v2 )
      free(v2);
    *(_QWORD *)(a1 + 32) = 0;
  }
}
