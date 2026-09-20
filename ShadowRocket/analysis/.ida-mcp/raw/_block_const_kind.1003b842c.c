// _block_const_kind @ 0x1003b842c
__int64 __fastcall block_const_kind(__int64 a1, __int64 a2)
{
  if ( !a1 || a1 != a2 || (*(_DWORD *)(a1 + 16) | 4) != 4 )
    sub_100522608(a1, a2);
  return jv_get_kind(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
}
