// _luaC_checkfinalizer @ 0x10042935c
__int64 __fastcall luaC_checkfinalizer(__int64 result, __int64 a2, __int64 a3)
{
  __int64 v4; // x20
  __int64 v5; // x21
  _QWORD *v6; // x8
  _QWORD *v7; // x9

  if ( a3 )
  {
    if ( (*(_BYTE *)(a2 + 9) & 8) == 0 && (*(_BYTE *)(a3 + 10) & 4) == 0 )
    {
      v4 = result;
      v5 = *(_QWORD *)(result + 24);
      result = luaT_gettm(a3, 2, *(_QWORD *)(v5 + 264));
      if ( result )
      {
        if ( (unsigned int)*(unsigned __int8 *)(v5 + 85) - 2 <= 3 )
        {
          *(_BYTE *)(a2 + 9) = *(_BYTE *)(a2 + 9) & 0xF8 | *(_BYTE *)(v5 + 84) & 3;
          if ( *(_QWORD *)(v5 + 96) == a2 )
          {
            do
              result = sub_1004294F0(v4);
            while ( result == a2 );
            *(_QWORD *)(v5 + 96) = result;
          }
        }
        v6 = (_QWORD *)(v5 + 88);
        do
        {
          v7 = v6;
          v6 = (_QWORD *)*v6;
        }
        while ( v6 != (_QWORD *)a2 );
        *v7 = *(_QWORD *)a2;
        *(_QWORD *)a2 = *(_QWORD *)(v5 + 104);
        *(_QWORD *)(v5 + 104) = a2;
        *(_BYTE *)(a2 + 9) |= 8u;
      }
    }
  }
  return result;
}
