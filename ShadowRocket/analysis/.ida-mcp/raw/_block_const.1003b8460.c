// _block_const @ 0x1003b8460
__int64 __fastcall block_const(__int64 a1, __int64 a2)
{
  if ( !a1 || a1 != a2 || (*(_DWORD *)(a1 + 16) | 4) != 4 )
    sub_100522630(a1, a2);
  return jv_copy(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
}
