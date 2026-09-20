// _luaX_token2str @ 0x10042c2c0
char *__fastcall luaX_token2str(__int64 a1, int a2)
{
  if ( a2 <= 256 )
    return (char *)luaO_pushfstring(*(_QWORD *)(a1 + 56), "'%c'");
  if ( (unsigned int)a2 > 0x120 )
    return off_100731DF0[a2 - 257];
  return (char *)luaO_pushfstring(*(_QWORD *)(a1 + 56), "'%s'");
}
