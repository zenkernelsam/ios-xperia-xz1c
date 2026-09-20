// _luaH_getn @ 0x100438374
__int64 __fastcall luaH_getn(__int64 a1)
{
  __int64 v2; // x23
  __int64 v3; // x8
  __int64 v4; // x22
  unsigned int v5; // w21
  __int64 *v6; // x0
  __int64 v7; // x20
  unsigned int v8; // w22
  __int64 *v9; // x0
  unsigned int v10; // w9

  v2 = *(unsigned int *)(a1 + 12);
  if ( (_DWORD)v2 && (v3 = *(_QWORD *)(a1 + 16), !*(_DWORD *)(v3 + 16LL * (unsigned int)(v2 - 1) + 8)) )
  {
    if ( (_DWORD)v2 == 1 )
    {
      return 0;
    }
    else
    {
      LODWORD(v7) = 0;
      do
      {
        v10 = (unsigned int)(v7 + v2) >> 1;
        if ( *(_DWORD *)(v3 + 16LL * (v10 - 1) + 8) )
        {
          v7 = v10;
        }
        else
        {
          LODWORD(v2) = (unsigned int)(v7 + v2) >> 1;
          v7 = (unsigned int)v7;
        }
      }
      while ( (unsigned int)(v2 - v7) > 1 );
    }
  }
  else if ( *(_UNKNOWN **)(a1 + 24) == &unk_1006648F0 )
  {
    return *(unsigned int *)(a1 + 12);
  }
  else
  {
    v4 = (unsigned int)(v2 + 1);
    if ( *((_DWORD *)luaH_getint(a1, v4) + 2) )
    {
      while ( !((unsigned int)v4 >> 30) )
      {
        v5 = 2 * v4;
        v6 = luaH_getint(a1, (unsigned int)(2 * v4));
        v7 = v4;
        v4 = (unsigned int)(2 * v4);
        if ( !*((_DWORD *)v6 + 2) )
          goto LABEL_12;
      }
      LODWORD(v7) = -1;
      do
      {
        v9 = luaH_getint(a1, (unsigned int)(v7 + 2));
        v7 = (unsigned int)(v7 + 1);
      }
      while ( *((_DWORD *)v9 + 2) );
    }
    else
    {
      v5 = v2 + 1;
      v7 = v2;
LABEL_12:
      if ( v5 - (unsigned int)v7 >= 2 )
      {
        do
        {
          v8 = (v5 + (unsigned int)v7) >> 1;
          if ( *((_DWORD *)luaH_getint(a1, v8) + 2) )
          {
            v7 = v8;
          }
          else
          {
            v5 = (v5 + (unsigned int)v7) >> 1;
            v7 = (unsigned int)v7;
          }
        }
        while ( v5 - (unsigned int)v7 > 1 );
      }
    }
  }
  return v7;
}
