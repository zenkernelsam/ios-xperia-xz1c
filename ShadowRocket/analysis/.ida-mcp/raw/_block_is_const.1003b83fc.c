// _block_is_const @ 0x1003b83fc
bool __fastcall block_is_const(__int64 a1, __int64 a2)
{
  _BOOL8 result; // x0
  int v4; // w8

  result = 0;
  if ( a1 && a1 == a2 )
  {
    v4 = *(_DWORD *)(a1 + 16);
    return !v4 || v4 == 4;
  }
  return result;
}
