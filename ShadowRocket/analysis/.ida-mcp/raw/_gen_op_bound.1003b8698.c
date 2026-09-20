// _gen_op_bound @ 0x1003b8698
__int64 __fastcall gen_op_bound(unsigned int a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0

  if ( !a2 || a2 != a3 )
    sub_100522798();
  result = gen_op_unbound(a1, *(const char **)(a2 + 88));
  *(_QWORD *)(result + 80) = a2;
  *(_DWORD *)(result + 96) = 0;
  return result;
}
