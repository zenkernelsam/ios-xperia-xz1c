// _luaX_next @ 0x10042c4fc
__n128 __fastcall luaX_next(_DWORD *a1)
{
  __n128 *v1; // x8
  int v2; // w9
  __n128 result; // q0

  v1 = (__n128 *)(a1 + 8);
  v2 = a1[8];
  a1[2] = a1[1];
  if ( v2 == 289 )
  {
    a1[4] = sub_10042C554(a1, a1 + 6);
  }
  else
  {
    result = *v1;
    *((_OWORD *)a1 + 1) = *((_OWORD *)a1 + 2);
    v1->n128_u32[0] = 289;
  }
  return result;
}
