// _onig_free_reg_callout_list @ 0x1003e473c
void __fastcall onig_free_reg_callout_list(int a1, char *a2)
{
  __int64 v3; // x20
  void **v4; // x21
  char *v5; // x22
  __int64 v6; // x24
  char *v7; // x25
  int v8; // w8
  __int64 v9; // x26
  void **v10; // x27
  void *v11; // x0

  if ( a2 )
  {
    if ( a1 >= 1 )
    {
      v3 = 0;
      v4 = (void **)(a2 + 80);
      v5 = a2 + 64;
      v6 = (unsigned int)a1;
      do
      {
        v7 = &a2[144 * v3];
        if ( *((_DWORD *)v7 + 1) == 1 )
        {
          v8 = *((_DWORD *)v7 + 15);
          if ( v8 >= 1 )
          {
            v9 = 0;
            v10 = v4;
            do
            {
              if ( *(_DWORD *)&v5[4 * v9] == 4 )
              {
                if ( *v10 )
                {
                  free(*v10);
                  v8 = *((_DWORD *)v7 + 15);
                }
              }
              ++v9;
              v10 += 2;
            }
            while ( v9 < v8 );
          }
        }
        else
        {
          v11 = (void *)*((_QWORD *)v7 + 7);
          if ( v11 )
            free(v11);
        }
        ++v3;
        v4 += 18;
        v5 += 144;
      }
      while ( v3 != v6 );
    }
    free(a2);
  }
}
