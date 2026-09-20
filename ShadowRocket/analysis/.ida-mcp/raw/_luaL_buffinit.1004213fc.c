// _luaL_buffinit @ 0x1004213fc
double __fastcall luaL_buffinit(__int64 a1, __int64 a2)
{
  double result; // d0

  *(_QWORD *)(a2 + 24) = a1;
  *(_QWORD *)a2 = a2 + 32;
  *(_OWORD *)(a2 + 8) = xmmword_100664510;
  *(_QWORD *)&result = 0x2000;
  return result;
}
