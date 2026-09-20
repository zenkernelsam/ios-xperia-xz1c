// _decContextSetStatus @ 0x1003bc2b8
__int64 __fastcall decContextSetStatus(__int64 a1, int a2)
{
  int v3; // w9

  v3 = *(_DWORD *)(a1 + 16);
  *(_DWORD *)(a1 + 20) |= a2;
  if ( (v3 & a2) != 0 )
    raise(8);
  return a1;
}
