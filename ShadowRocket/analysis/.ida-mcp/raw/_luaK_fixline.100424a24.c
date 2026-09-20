// _luaK_fixline @ 0x100424a24
int *__fastcall luaK_fixline(int *result, int a2)
{
  *(_DWORD *)(*(_QWORD *)(*(_QWORD *)result + 72LL) + 4LL * result[8] - 4) = a2;
  return result;
}
