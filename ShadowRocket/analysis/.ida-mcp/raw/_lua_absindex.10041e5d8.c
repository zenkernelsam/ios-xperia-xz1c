// _lua_absindex @ 0x10041e5d8
__int64 __fastcall lua_absindex(__int64 a1, __int64 a2)
{
  if ( (unsigned int)(a2 - 1) >= 0xFFF0B9D8 )
    return (unsigned int)((*(_QWORD *)(a1 + 16) - **(_QWORD **)(a1 + 32)) >> 4) + (unsigned int)a2;
  return a2;
}
