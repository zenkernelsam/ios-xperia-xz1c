// _gen_op_var_fresh @ 0x1003b8658
__int64 __fastcall gen_op_var_fresh(unsigned int a1, const char *a2)
{
  __int64 result; // x0

  if ( (opcode_describe(a1)[16] & 4) == 0 )
    sub_100522770();
  result = gen_op_unbound(a1, a2);
  *(_QWORD *)(result + 80) = result;
  return result;
}
