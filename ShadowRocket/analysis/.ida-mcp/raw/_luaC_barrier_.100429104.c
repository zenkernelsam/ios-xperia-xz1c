// _luaC_barrier_ @ 0x100429104
__int64 __fastcall luaC_barrier_(__int64 a1, __int64 a2)
{
  __int64 result; // x0

  result = *(_QWORD *)(a1 + 24);
  if ( *(unsigned __int8 *)(result + 85) <= 1u )
    return sub_100429134();
  *(_BYTE *)(a2 + 9) = *(_BYTE *)(a2 + 9) & 0xF8 | *(_BYTE *)(result + 84) & 3;
  return result;
}
