// _luaF_initupvals @ 0x100428e1c
__int64 __fastcall luaF_initupvals(__int64 result, __int64 a2)
{
  __int64 v3; // x20
  unsigned __int64 v4; // x21
  __int64 v5; // x22

  if ( *(_BYTE *)(a2 + 10) )
  {
    v3 = result;
    v4 = 0;
    v5 = a2 + 32;
    do
    {
      result = luaM_realloc_(v3, 0, 0, 32);
      *(_QWORD *)result = result + 16;
      *(_QWORD *)(result + 8) = 1;
      *(_DWORD *)(result + 24) = 0;
      *(_QWORD *)(v5 + 8 * v4++) = result;
    }
    while ( v4 < *(unsigned __int8 *)(a2 + 10) );
  }
  return result;
}
