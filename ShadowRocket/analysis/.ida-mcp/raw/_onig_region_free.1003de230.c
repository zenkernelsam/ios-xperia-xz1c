// _onig_region_free @ 0x1003de230
void __fastcall onig_region_free(_QWORD *a1, int a2)
{
  void *v4; // x0
  void *v5; // x0

  if ( a1 )
  {
    if ( *(int *)a1 >= 1 )
    {
      v4 = (void *)a1[1];
      if ( v4 )
        free(v4);
      v5 = (void *)a1[2];
      if ( v5 )
        free(v5);
      *(_DWORD *)a1 = 0;
    }
    if ( a1[3] )
    {
      sub_1003E2C80();
      a1[3] = 0;
    }
    if ( a2 )
      free(a1);
  }
}
