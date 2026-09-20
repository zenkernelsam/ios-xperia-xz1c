// _lua_sethook @ 0x100426388
__int64 __fastcall lua_sethook(__int64 result, __int64 a2, int a3, int a4)
{
  __int64 v4; // x8
  __int64 v5; // x8
  char v6; // w8

  v4 = *(_QWORD *)(result + 32);
  if ( (*(_BYTE *)(v4 + 66) & 2) != 0 )
    *(_QWORD *)(result + 40) = *(_QWORD *)(v4 + 40);
  if ( a3 )
    v5 = a2;
  else
    v5 = 0;
  *(_QWORD *)(result + 168) = v5;
  *(_DWORD *)(result + 188) = a4;
  *(_DWORD *)(result + 192) = a4;
  if ( a2 )
    v6 = a3;
  else
    v6 = 0;
  *(_BYTE *)(result + 200) = v6;
  return result;
}
