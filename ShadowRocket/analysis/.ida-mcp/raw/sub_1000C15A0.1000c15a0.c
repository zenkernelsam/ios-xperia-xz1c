// sub_1000C15A0 @ 0x1000c15a0
size_t __fastcall sub_1000C15A0(__int64 a1, const void *a2, size_t a3)
{
  size_t result; // x0
  void *v7; // x0

  result = *(_QWORD *)(a1 + 16);
  if ( a3 )
  {
    sub_1000C1614(a1, result + a3);
    v7 = (void *)(*(_QWORD *)(a1 + 32) + *(_QWORD *)(a1 + 16));
    if ( a2 )
      memcpy(v7, a2, a3);
    else
      bzero(v7, a3);
    result = *(_QWORD *)(a1 + 16) + a3;
    *(_QWORD *)(a1 + 16) = result;
  }
  return result;
}
