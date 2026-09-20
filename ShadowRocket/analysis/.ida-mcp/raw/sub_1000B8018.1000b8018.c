// sub_1000B8018 @ 0x1000b8018
void __fastcall sub_1000B8018(_QWORD *a1)
{
  const void *v2; // x0

  if ( a1 )
  {
    v2 = (const void *)a1[4];
    if ( v2 )
      CFRelease(v2);
    free(a1);
  }
}
