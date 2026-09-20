// sub_1000C1614 @ 0x1000c1614
__int64 __fastcall sub_1000C1614(__int64 a1, size_t __size)
{
  void *v4; // x0
  void *v5; // x8

  if ( *(int *)a1 < 1 )
    return 0;
  if ( *(_QWORD *)(a1 + 24) >= __size )
    return 0;
  v4 = realloc(*(void **)(a1 + 32), __size);
  if ( !v4 )
    return 0xFFFFFFFFLL;
  v5 = v4;
  *(_QWORD *)(a1 + 24) = __size;
  *(_QWORD *)(a1 + 32) = v5;
  return 0;
}
