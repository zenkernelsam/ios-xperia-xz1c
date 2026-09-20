// _wa_sudoku_client_build_intent @ 0x1004b89e8
bool __fastcall wa_sudoku_client_build_intent(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        size_t a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int128 a9,
        __int128 a10)
{
  _BOOL8 v11; // x22
  int v13; // w20
  int v15; // w8
  int v16; // w0
  __int128 v17; // [xsp+0h] [xbp-40h] BYREF
  __int128 v18; // [xsp+10h] [xbp-30h]

  v17 = 0u;
  v18 = 0u;
  if ( !a1 )
    return 0;
  v11 = 0;
  if ( a5 && *(_BYTE *)(a1 + 312) )
  {
    v13 = a2;
    if ( (_DWORD)a2 != 20 && *(_BYTE *)(a1 + 313) )
      return 0;
    v11 = 0;
    if ( (int)a2 > 17 )
    {
      if ( (_DWORD)a2 == 18 )
      {
        if ( a4 )
          return 0;
        v15 = 4;
      }
      else
      {
        if ( (_DWORD)a2 != 20 )
          return v11;
        if ( a4 )
          return 0;
        v15 = 16;
      }
    }
    else if ( (_DWORD)a2 == 16 )
    {
      v11 = 0;
      if ( !a3 || !a4 )
        return v11;
      v15 = 1;
    }
    else
    {
      if ( (_DWORD)a2 != 17 )
        return v11;
      if ( a4 )
        return 0;
      v15 = 2;
    }
    if ( (*(_DWORD *)(a1 + 300) & v15) != 0
      && (unsigned int)wa_sudoku_write_kip_message(
                         (__int64)&v17,
                         a2,
                         a3,
                         a4,
                         a5,
                         a6,
                         a7,
                         a8,
                         v17,
                         *((__int64 *)&v17 + 1),
                         (void *)v18,
                         *((const void **)&v18 + 1)) )
    {
      v16 = sub_1004B8300(a1, v18, v17, a5);
      v11 = v16 != 0;
      if ( v13 != 20 && v16 )
      {
        v11 = 1;
        *(_BYTE *)(a1 + 313) = 1;
      }
    }
    else
    {
      v11 = 0;
    }
    sub_1004B8158(&v17);
  }
  return v11;
}
