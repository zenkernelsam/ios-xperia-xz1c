// _luaK_nil @ 0x100423168
int *__fastcall luaK_nil(int *result, int a2, int a3)
{
  __int64 v3; // x8
  __int64 v4; // x8
  unsigned int v5; // w9
  int v6; // w10
  int v7; // w11
  int v8; // w12
  int v11; // w10

  v3 = result[8];
  if ( (int)v3 <= result[9] )
    return (int *)sub_100423464();
  v4 = *(_QWORD *)(*(_QWORD *)result + 56LL) + 4 * v3;
  v5 = *(_DWORD *)(v4 - 4);
  if ( (v5 & 0x3F) != 4 )
    return (int *)sub_100423464();
  v6 = a3 + a2;
  v7 = (unsigned __int8)(v5 >> 6);
  v8 = (v5 >> 23) + v7;
  if ( (v7 > a2 || v8 + 1 < a2) && (v7 < a2 || v7 > v6) )
    return (int *)sub_100423464();
  if ( v7 >= a2 )
    v7 = a2;
  if ( v8 >= v6 )
    v11 = (v5 >> 23) + (unsigned __int8)(v5 >> 6);
  else
    v11 = v6 + 511;
  *(_DWORD *)(v4 - 4) = v5 & 0x7FC004 | ((unsigned __int8)v7 << 6) | ((v11 - v7) << 23);
  return result;
}
