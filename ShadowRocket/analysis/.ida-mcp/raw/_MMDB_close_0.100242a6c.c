// _MMDB_close_0 @ 0x100242a6c
void __fastcall MMDB_close_0(__int64 a1)
{
  void *v2; // x0
  void *v3; // x0
  void *v4; // x0
  unsigned __int64 v5; // x20
  unsigned __int64 v6; // x9
  unsigned __int64 v7; // x8
  unsigned __int64 i; // x20
  void **v9; // x0
  __int64 v10; // x8
  __int64 v11; // x8

  if ( a1 )
  {
    v2 = *(void **)(a1 + 8);
    if ( v2 )
    {
      free(v2);
      *(_QWORD *)(a1 + 8) = 0;
    }
    v3 = *(void **)(a1 + 24);
    if ( v3 )
      munmap(v3, *(_QWORD *)(a1 + 16));
    v4 = *(void **)(a1 + 88);
    if ( v4 )
    {
      free(v4);
      *(_QWORD *)(a1 + 88) = 0;
    }
    if ( *(_QWORD *)(a1 + 96) )
    {
      v5 = 0;
      do
      {
        free(*(void **)(*(_QWORD *)(a1 + 104) + 8 * v5));
        v6 = *(_QWORD *)(a1 + 96);
        *(_QWORD *)(*(_QWORD *)(a1 + 104) + 8 * v5++) = 0;
      }
      while ( v5 < v6 );
      free(*(void **)(a1 + 104));
      *(_QWORD *)(a1 + 104) = 0;
    }
    v7 = *(_QWORD *)(a1 + 128);
    if ( v7 )
    {
      for ( i = 0; i < v7; ++i )
      {
        v9 = *(void ***)(*(_QWORD *)(a1 + 136) + 8 * i);
        if ( v9 )
        {
          if ( *v9 )
          {
            free(*v9);
            v10 = *(_QWORD *)(a1 + 136);
            **(_QWORD **)(v10 + 8 * i) = 0;
            v9 = *(void ***)(v10 + 8 * i);
          }
          if ( v9[1] )
          {
            free(v9[1]);
            v11 = *(_QWORD *)(a1 + 136);
            *(_QWORD *)(*(_QWORD *)(v11 + 8 * i) + 8LL) = 0;
            v9 = *(void ***)(v11 + 8 * i);
          }
          free(v9);
          v7 = *(_QWORD *)(a1 + 128);
          *(_QWORD *)(*(_QWORD *)(a1 + 136) + 8 * i) = 0;
        }
      }
      free(*(void **)(a1 + 136));
      *(_QWORD *)(a1 + 136) = 0;
    }
  }
}
