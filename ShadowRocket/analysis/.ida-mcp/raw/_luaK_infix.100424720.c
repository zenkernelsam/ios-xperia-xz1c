// _luaK_infix @ 0x100424720
_DWORD *__fastcall luaK_infix(_DWORD *result, unsigned int a2, int *a3)
{
  if ( a2 >= 0xC )
  {
    switch ( a2 )
    {
      case 0xCu:
        return (_DWORD *)luaK_exp2nextreg((__int64)result, a3);
      case 0x14u:
        return (_DWORD *)luaK_goiffalse(result, a3);
      case 0x13u:
        return (_DWORD *)luaK_goiftrue(result, a3);
    }
    return (_DWORD *)luaK_exp2RK((__int64)result, a3);
  }
  if ( a3[4] != -1 || a3[5] != -1 || (unsigned int)(*a3 - 5) >= 2 )
    return (_DWORD *)luaK_exp2RK((__int64)result, a3);
  return result;
}
