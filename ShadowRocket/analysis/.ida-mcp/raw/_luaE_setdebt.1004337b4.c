// _luaE_setdebt @ 0x1004337b4
__int64 __fastcall luaE_setdebt(__int64 result, __int64 a2)
{
  *(_QWORD *)(result + 16) += *(_QWORD *)(result + 24) - a2;
  *(_QWORD *)(result + 24) = a2;
  return result;
}
