// sub_10017BA68 @ 0x10017ba68
__int64 __fastcall sub_10017BA68(__int64 a1, __int64 a2)
{
  __int64 v3; // x21
  __int64 v4; // x20
  void *v5; // x0
  __int64 v6; // x0
  __int64 v7; // x8
  __int16 v8; // w9
  _BYTE v10[80]; // [xsp+4h] [xbp-8Ch] BYREF
  __int64 v11; // [xsp+54h] [xbp-3Ch] BYREF
  __int16 v12; // [xsp+5Ch] [xbp-34h]

  v3 = *(_QWORD *)(a1 + 16);
  v4 = (int)dword_10055F540[*(unsigned __int8 *)(v3 + 112)];
  __memcpy_chk(v10, a1 + 32, v4, 80);
  v5 = memcpy(&v10[v4], (const void *)(v3 + 32), *(_QWORD *)(v3 + 24));
  **(_BYTE **)(a2 + 32) |= 0x10u;
  v6 = sub_1002686EC(v5);
  sub_100271474(v6, v10, (int)v4 + *(_DWORD *)(v3 + 24), *(_QWORD *)(a2 + 32), *(_QWORD *)(a2 + 16), &v11, 0);
  sub_1000C1614(a2, *(_QWORD *)(a2 + 16) + 10LL);
  v7 = *(_QWORD *)(a2 + 32) + *(_QWORD *)(a2 + 16);
  v8 = v12;
  *(_QWORD *)v7 = v11;
  *(_WORD *)(v7 + 8) = v8;
  *(_QWORD *)(a2 + 16) += 10LL;
  return 0;
}
