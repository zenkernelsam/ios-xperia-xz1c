// _gen_call @ 0x1003b9494
__int64 __fastcall gen_call(const char *a1, __int64 *a2, __int64 a3)
{
  __int64 result; // x0
  int i; // w8
  int v7; // w9

  result = gen_op_unbound(0x1Cu, a1);
  *(_QWORD *)(result + 128) = a2;
  *(_QWORD *)(result + 136) = a3;
  for ( i = 0; a2; a2 = (__int64 *)*a2 )
  {
    v7 = *((_DWORD *)a2 + 4);
    if ( (unsigned int)(v7 - 33) >= 2 && v7 != 31 )
      sub_100522928();
    ++i;
  }
  *(_DWORD *)(result + 108) = i;
  return result;
}
