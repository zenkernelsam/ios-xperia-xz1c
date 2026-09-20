// _decContextClearStatus @ 0x1003bc200
__int64 __fastcall decContextClearStatus(__int64 result, int a2)
{
  *(_DWORD *)(result + 20) &= ~a2;
  return result;
}
