// _onig_st_free_table @ 0x1003ef070
void __fastcall onig_st_free_table(__int64 a1)
{
  int v2; // w8
  __int64 i; // x20
  _QWORD *v4; // x0
  _QWORD *v5; // x21

  v2 = *(_DWORD *)(a1 + 8);
  if ( v2 >= 1 )
  {
    for ( i = 0; i < v2; ++i )
    {
      v4 = *(_QWORD **)(*(_QWORD *)(a1 + 16) + 8 * i);
      if ( v4 )
      {
        do
        {
          v5 = (_QWORD *)v4[3];
          free(v4);
          v4 = v5;
        }
        while ( v5 );
        v2 = *(_DWORD *)(a1 + 8);
      }
    }
  }
  free(*(void **)(a1 + 16));
  free((void *)a1);
}
