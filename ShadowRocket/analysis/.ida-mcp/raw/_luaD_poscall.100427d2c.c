// _luaD_poscall @ 0x100427d2c
__int64 __fastcall luaD_poscall(__int64 a1, char *a2, int a3)
{
  __int64 *v5; // x21
  char *v6; // x22
  __int64 v7; // x10
  __int64 v8; // x9
  int v9; // w8
  int v10; // w10
  bool v11; // cc
  unsigned int v12; // w10
  __int64 v13; // x11

  v5 = *(__int64 **)(a1 + 32);
  if ( (*(_BYTE *)(a1 + 200) & 6) != 0 )
  {
    if ( (*(_BYTE *)(a1 + 200) & 2) != 0 )
    {
      v6 = &a2[-*(_QWORD *)(a1 + 56)];
      luaD_hook(a1, 1, -1);
      a2 = &v6[*(_QWORD *)(a1 + 56)];
    }
    v7 = v5[2];
    *(_QWORD *)(a1 + 40) = *(_QWORD *)(v7 + 40);
  }
  else
  {
    v7 = v5[2];
  }
  v8 = *v5;
  v9 = *((__int16 *)v5 + 32);
  *(_QWORD *)(a1 + 32) = v7;
  v10 = v9;
  if ( v9 )
    v11 = a3 < 1;
  else
    v11 = 1;
  if ( !v11 )
  {
    do
    {
      *(_OWORD *)v8 = *(_OWORD *)a2;
      v8 += 16;
      if ( !--v10 )
        break;
      a2 += 16;
      v11 = (unsigned int)a3-- > 1;
    }
    while ( v11 );
  }
  if ( v10 < 1 )
  {
    v13 = v8;
  }
  else
  {
    v12 = v10 + 1;
    do
    {
      v13 = v8 + 16;
      *(_DWORD *)(v8 + 8) = 0;
      --v12;
      v8 += 16;
    }
    while ( v12 > 1 );
  }
  *(_QWORD *)(a1 + 16) = v13;
  return (unsigned int)(v9 + 1);
}
