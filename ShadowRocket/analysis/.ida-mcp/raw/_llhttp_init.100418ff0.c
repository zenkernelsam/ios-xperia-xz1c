// _llhttp_init @ 0x100418ff0
__int64 __fastcall llhttp_init(__int64 a1, char a2, __int64 a3)
{
  __int64 result; // x0

  result = llhttp__internal_init();
  *(_BYTE *)(a1 + 72) = a2;
  *(_QWORD *)(a1 + 88) = a3;
  return result;
}
