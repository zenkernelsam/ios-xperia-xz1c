// _block_module_meta @ 0x1003b90ec
__int64 __fastcall block_module_meta(__int64 a1)
{
  if ( a1 && *(_DWORD *)(a1 + 16) == 38 )
    return jv_copy(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
  else
    return jv_null();
}
