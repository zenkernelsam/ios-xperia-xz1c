// _lua_resume @ 0x100427ebc
__int64 __fastcall lua_resume(__int64 a1, __int64 a2, int a3)
{
  __int16 v4; // w8
  __int16 v5; // w22
  __int64 v6; // x0
  __int64 v7; // x20
  __int64 v8; // x23
  unsigned int v10; // [xsp+8h] [xbp-48h] BYREF
  int v11; // [xsp+Ch] [xbp-44h] BYREF

  v11 = a3;
  if ( a2 )
    v4 = *(_WORD *)(a2 + 198) + 1;
  else
    v4 = 1;
  v5 = *(_WORD *)(a1 + 196);
  *(_WORD *)(a1 + 198) = v4;
  *(_WORD *)(a1 + 196) = 0;
  v6 = luaD_rawrunprotected(a1, (void (__fastcall *)(__int64, __int64))sub_100428020, (__int64)&v11);
  v10 = v6;
  if ( (_DWORD)v6 == -1 )
  {
    v7 = 2;
  }
  else
  {
    v7 = v6;
    if ( (int)v6 >= 2 )
    {
LABEL_6:
      v8 = *(_QWORD *)(a1 + 32);
      if ( v8 )
      {
        do
        {
          if ( (*(_BYTE *)(v8 + 66) & 0x10) != 0 )
          {
            luaF_close(a1, *(_QWORD *)(a1 + 56) + *(_QWORD *)(v8 + 56));
            sub_10042751C(a1);
            *(_QWORD *)(a1 + 32) = v8;
            *(_BYTE *)(a1 + 201) = *(_BYTE *)(v8 + 66) & 1;
            *(_WORD *)(a1 + 196) = 0;
            luaD_shrinkstack(a1);
            *(_QWORD *)(a1 + 176) = *(_QWORD *)(v8 + 40);
            v7 = luaD_rawrunprotected(a1, (void (__fastcall *)(__int64, __int64))sub_100428130, (__int64)&v10);
            v10 = v7;
            if ( (int)v7 > 1 )
              goto LABEL_6;
            goto LABEL_15;
          }
          v8 = *(_QWORD *)(v8 + 16);
        }
        while ( v8 );
        if ( (int)v7 < 2 )
          goto LABEL_15;
      }
      *(_BYTE *)(a1 + 10) = v7;
      sub_10042751C(a1);
      *(_QWORD *)(*(_QWORD *)(a1 + 32) + 8LL) = *(_QWORD *)(a1 + 16);
      v7 = v10;
    }
  }
LABEL_15:
  *(_WORD *)(a1 + 196) = v5;
  --*(_WORD *)(a1 + 198);
  return v7;
}
