// sub_10017BB74 @ 0x10017bb74
__int64 __fastcall sub_10017BB74(__int64 a1, __int64 a2, unsigned int *a3)
{
  __int64 v5; // x21
  size_t v6; // x22
  unsigned int v7; // w24
  __int64 v8; // x0
  __int64 v9; // x0
  __int64 v10; // x8
  __int64 v11; // x9
  _BYTE v13[20]; // [xsp+0h] [xbp-70h] BYREF
  __int64 v14; // [xsp+14h] [xbp-5Ch] BYREF
  __int16 v15; // [xsp+1Ch] [xbp-54h]

  v5 = (int)dword_10055F540[*(unsigned __int8 *)(*(_QWORD *)(a1 + 16) + 112LL)];
  v6 = *(_QWORD *)(a2 + 16);
  v7 = bswap32(*a3);
  v8 = __memcpy_chk(v13, a1 + 32, v5, 20);
  *(_DWORD *)&v13[v5] = v7;
  v9 = sub_1002686EC(v8);
  sub_100271474(v9, v13, (int)v5 + 4, *(_QWORD *)(a2 + 32), v6, &v14, 0);
  sub_1000C1614(a2, v6 + 12);
  memmove((void *)(*(_QWORD *)(a2 + 32) + 12LL), *(const void **)(a2 + 32), v6);
  v10 = *(_QWORD *)(a2 + 32);
  v11 = v14;
  *(_WORD *)(v10 + 10) = v15;
  *(_QWORD *)(v10 + 2) = v11;
  **(_WORD **)(a2 + 32) = bswap32(v6) >> 16;
  ++*a3;
  *(_QWORD *)(a2 + 16) = v6 + 12;
  return 0;
}
