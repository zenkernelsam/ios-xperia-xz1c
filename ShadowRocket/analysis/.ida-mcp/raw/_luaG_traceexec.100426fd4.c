// _luaG_traceexec @ 0x100426fd4
__int64 __fastcall luaG_traceexec(__int64 result)
{
  __int64 v1; // x19
  __int64 v2; // x20
  char v3; // w22
  _BYTE *v4; // x8
  char v5; // w9
  int v6; // w21
  __int64 v7; // x9
  unsigned __int64 v8; // x10
  __int64 v9; // x8
  __int64 v10; // x9
  __int64 v11; // x2
  unsigned __int64 v12; // x11
  int v13; // w8
  __int64 v14; // x8
  __int64 v15; // x0

  v1 = result;
  v2 = *(_QWORD *)(result + 32);
  v3 = *(_BYTE *)(result + 200);
  if ( (v3 & 8) != 0 && !*(_DWORD *)(result + 192) )
  {
    *(_DWORD *)(result + 192) = *(_DWORD *)(result + 188);
    v4 = (_BYTE *)(v2 + 66);
    v5 = *(_BYTE *)(v2 + 66);
    if ( (v5 & 0x40) == 0 )
    {
      result = luaD_hook(result, 3, 0xFFFFFFFFLL);
      v6 = 1;
      if ( (v3 & 4) == 0 )
        goto LABEL_19;
      goto LABEL_5;
    }
LABEL_11:
    *v4 = v5 & 0xBF;
    return result;
  }
  v4 = (_BYTE *)(v2 + 66);
  v5 = *(_BYTE *)(v2 + 66);
  if ( (v5 & 0x40) != 0 )
    goto LABEL_11;
  v6 = 0;
  if ( (*(_BYTE *)(result + 200) & 4) == 0 )
    goto LABEL_19;
LABEL_5:
  v7 = *(_QWORD *)(**(_QWORD **)v2 + 24LL);
  v8 = *(_QWORD *)(v2 + 40);
  v9 = *(_QWORD *)(v7 + 56);
  v10 = *(_QWORD *)(v7 + 72);
  if ( v10 )
  {
    v11 = *(unsigned int *)(v10 + 4LL * (int)(((v8 - v9) >> 2) - 1));
    if ( (unsigned int)((v8 - v9) >> 2) == 1 )
      goto LABEL_18;
  }
  else
  {
    v11 = 0xFFFFFFFFLL;
    if ( (unsigned int)((v8 - v9) >> 2) == 1 )
    {
LABEL_18:
      result = luaD_hook(v1, 2, v11);
      goto LABEL_19;
    }
  }
  v12 = *(_QWORD *)(v1 + 40);
  if ( v8 <= v12 )
    goto LABEL_18;
  v13 = v10 ? *(_DWORD *)(v10 + 4 * ((__int64)(((v12 - v9) << 30) - 0x100000000LL) >> 32)) : -1;
  if ( (_DWORD)v11 != v13 )
    goto LABEL_18;
LABEL_19:
  v14 = *(_QWORD *)(v2 + 40);
  *(_QWORD *)(v1 + 40) = v14;
  if ( *(_BYTE *)(v1 + 10) == 1 )
  {
    if ( v6 )
    {
      *(_DWORD *)(v1 + 192) = 1;
      v14 = *(_QWORD *)(v2 + 40);
    }
    *(_QWORD *)(v2 + 40) = v14 - 4;
    *(_BYTE *)(v2 + 66) |= 0x40u;
    *(_QWORD *)v2 = *(_QWORD *)(v1 + 16) - 16LL;
    v15 = luaD_throw(v1, 1);
    return sub_100427128(v15);
  }
  return result;
}
