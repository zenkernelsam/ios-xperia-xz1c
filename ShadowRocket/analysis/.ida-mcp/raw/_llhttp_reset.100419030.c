// _llhttp_reset @ 0x100419030
__int64 __fastcall llhttp_reset(__int64 a1)
{
  char v2; // w20
  __int64 v3; // x21
  __int64 v4; // x22
  __int16 v5; // w23
  __int64 result; // x0

  v2 = *(_BYTE *)(a1 + 72);
  v3 = *(_QWORD *)(a1 + 88);
  v4 = *(_QWORD *)(a1 + 48);
  v5 = *(_WORD *)(a1 + 78);
  result = llhttp__internal_init();
  *(_BYTE *)(a1 + 72) = v2;
  *(_QWORD *)(a1 + 88) = v3;
  *(_QWORD *)(a1 + 48) = v4;
  *(_WORD *)(a1 + 78) = v5;
  return result;
}
