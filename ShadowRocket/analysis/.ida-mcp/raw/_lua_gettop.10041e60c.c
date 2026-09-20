// _lua_gettop @ 0x10041e60c
unsigned __int64 __fastcall lua_gettop(__int64 a1)
{
  return (unsigned __int64)(*(_QWORD *)(a1 + 16) - **(_QWORD **)(a1 + 32) - 16LL) >> 4;
}
