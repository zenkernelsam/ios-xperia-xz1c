// _inst_set_target @ 0x1003b8578
char *__fastcall inst_set_target(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  char *result; // x0

  if ( !a1 || a1 != a2 )
    sub_100522720();
  result = opcode_describe(*(_DWORD *)(a1 + 16));
  if ( (result[16] & 8) == 0 )
    sub_1005226F8();
  if ( !a4 )
    sub_1005226D0();
  *(_QWORD *)(a1 + 32) = a4;
  return result;
}
