// _luaC_upvalbarrier_ @ 0x10042928c
__int64 __fastcall luaC_upvalbarrier_(__int64 a1, __int64 a2)
{
  __int64 result; // x0

  result = *(_QWORD *)(a1 + 24);
  if ( *(unsigned __int8 *)(result + 85) <= 1u && (*(_BYTE *)(**(_QWORD **)a2 + 9LL) & 3) != 0 )
    return sub_100429134();
  return result;
}
