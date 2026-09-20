// _wa_sudoku_client_new @ 0x1004b7eac
_QWORD *__fastcall wa_sudoku_client_new(
        const char **a1,
        unsigned int *a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int128 a9,
        __int128 a10,
        __int128 a11,
        __int128 a12)
{
  int v14; // w21
  int v15; // w22
  const char *v16; // x26
  const char *v17; // x24
  const char *v18; // x25
  _QWORD *v19; // x19
  char *v20; // x27
  char *v21; // x26
  unsigned int v22; // w8
  bool v23; // w9
  _DWORD *v25; // x23
  _DWORD *v26; // x0
  __int64 v27; // x3
  __int64 v28; // x3
  __int64 v29; // x4
  __int64 v30; // x5
  __int64 v31; // x6
  __int64 v32; // x7
  _OWORD v33[2]; // [xsp+0h] [xbp-A0h] BYREF
  _OWORD v34[2]; // [xsp+20h] [xbp-80h] BYREF

  memset(v34, 0, sizeof(v34));
  memset(v33, 0, sizeof(v33));
  if ( a2 )
  {
    v14 = *a2;
    v15 = a2[1];
    if ( !a1 )
      return 0;
  }
  else
  {
    v14 = 0;
    v15 = 0;
    if ( !a1 )
      return 0;
  }
  v16 = a1[1];
  if ( !v16 )
    return 0;
  v17 = *a1;
  if ( !*a1 )
    return 0;
  v18 = a1[4];
  if ( !v18 )
    return 0;
  v19 = 0;
  if ( a1[5] )
  {
    if ( (unsigned int)v14 <= 0x64 )
    {
      v19 = 0;
      if ( v15 >= v14 && v15 <= 100 )
      {
        v19 = calloc(1u, 0x140u);
        if ( v19 )
        {
          v20 = strdup(v16);
          *v19 = v20;
          v21 = strdup(v17);
          v19[1] = v21;
          *((_WORD *)v19 + 154) = *((_WORD *)a1 + 26);
          *((_DWORD *)v19 + 76) = *((_DWORD *)a1 + 12);
          v22 = 23;
          if ( a2 )
          {
            v23 = a2[2] != 0;
            if ( a2[3] )
              v22 = a2[3];
            else
              v22 = 23;
          }
          else
          {
            v23 = 0;
          }
          *((_BYTE *)v19 + 310) = v23;
          *((_DWORD *)v19 + 74) = v22;
          v25 = wa_sudoku_obfs_new_with_table((__int64)v18, (__int64)v17, v14, v15);
          v19[17] = v25;
          v26 = wa_sudoku_obfs_new_with_table((__int64)a1[5], (__int64)*a1, v14, v15);
          v19[18] = v26;
          if ( !v20
            || !v21
            || !v25
            || !v26
            || !(unsigned int)wa_sudoku_derive_psk_directional_bases(v21, (__int64)v34, (__int64)v33, v27)
            || !(unsigned int)wa_sudoku_record_init(
                                (__int64)(v19 + 2),
                                v34,
                                v33,
                                v28,
                                v29,
                                v30,
                                v31,
                                v32,
                                v33[0],
                                SDWORD1(v33[0]),
                                *((__int64 *)&v33[0] + 1))
            || !(unsigned int)wa_sudoku_record_set_method((__int64)(v19 + 2), *((unsigned __int8 *)v19 + 308)) )
          {
            wa_sudoku_client_free(v19);
            v19 = 0;
          }
          sodium_memzero((__int64)v33, 0x20u);
          sodium_memzero((__int64)v34, 0x20u);
        }
      }
    }
  }
  return v19;
}
