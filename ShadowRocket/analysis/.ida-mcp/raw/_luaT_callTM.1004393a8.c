// _luaT_callTM @ 0x1004393a8
__n128 __fastcall luaT_callTM(_QWORD *a1, _OWORD *a2, _OWORD *a3, _OWORD *a4, _OWORD *a5, int a6)
{
  __int64 v9; // x22
  _OWORD *v10; // x8
  _OWORD *v11; // x8
  _OWORD *v12; // x8
  _OWORD *v13; // x8
  __n128 result; // q0
  __int64 v15; // x9
  __n128 *v16; // x11

  v9 = a1[7];
  v10 = (_OWORD *)a1[2];
  a1[2] = v10 + 1;
  *v10 = *a2;
  v11 = (_OWORD *)a1[2];
  a1[2] = v11 + 1;
  *v11 = *a3;
  v12 = (_OWORD *)a1[2];
  a1[2] = v12 + 1;
  *v12 = *a4;
  if ( !a6 )
  {
    v13 = (_OWORD *)a1[2];
    a1[2] = v13 + 1;
    *v13 = *a5;
  }
  luaD_call((__int64)a1, (char *)(a1[2] - 16LL * (4 - a6)), a6, *(_BYTE *)(a1[4] + 66LL) & 2);
  if ( a6 )
  {
    v15 = a1[7];
    v16 = (__n128 *)(a1[2] - 16LL);
    a1[2] = v16;
    result = *v16;
    *(__n128 *)((char *)a5 + v15 - v9) = *v16;
  }
  return result;
}
