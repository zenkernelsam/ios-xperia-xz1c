// _wa_sudoku_table_free @ 0x1004be144
void __fastcall wa_sudoku_table_free(unsigned __int64 *a1)
{
  unsigned __int64 *v2; // x8
  unsigned __int64 v3; // x9
  unsigned __int64 v4; // x9
  void *v5; // x0
  rsize_t v6; // x1
  bool v7; // zf
  void *v8; // x0
  unsigned __int64 v9; // x8

  if ( a1 )
  {
    v2 = a1 + 2566;
    do
    {
      v3 = __ldaxr(v2);
      v4 = v3 - 1;
    }
    while ( __stlxr(v4, v2) );
    if ( !v4 )
    {
      v5 = (void *)a1[512];
      v6 = 4 * a1[513];
      if ( v5 )
        v7 = v6 == 0;
      else
        v7 = 1;
      if ( !v7 )
      {
        sodium_memzero((__int64)v5, v6);
        v5 = (void *)a1[512];
      }
      free(v5);
      v8 = (void *)a1[514];
      if ( v8 )
      {
        v9 = a1[516];
        if ( v9 )
        {
          sodium_memzero((__int64)v8, 5 * v9);
          v8 = (void *)a1[514];
        }
      }
      free(v8);
      sodium_memzero((__int64)a1, 0x54F8u);
      free(a1);
    }
  }
}
