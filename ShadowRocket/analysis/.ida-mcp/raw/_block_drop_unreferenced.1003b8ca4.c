// _block_drop_unreferenced @ 0x1003b8ca4
__int64 __fastcall block_drop_unreferenced(__int64 a1)
{
  __int64 v2; // x19
  __int64 v3; // x20
  __int64 v4; // x22
  __int64 v6; // [xsp+0h] [xbp-30h] BYREF
  __int64 v7; // [xsp+8h] [xbp-28h]

  sub_1003B8D44();
  if ( !a1 )
    return 0;
  v2 = 0;
  v3 = 0;
  do
  {
    v4 = *(_QWORD *)a1;
    if ( *(_QWORD *)a1 )
    {
      *(_QWORD *)(v4 + 8) = 0;
      *(_QWORD *)a1 = 0;
    }
    if ( *(_QWORD *)(a1 + 80) == a1 && !*(_DWORD *)(a1 + 100) )
    {
      sub_1003B8DC4(a1);
    }
    else
    {
      v6 = v3;
      v7 = v2;
      block_append(&v6, a1, a1);
      v3 = v6;
      v2 = v7;
    }
    a1 = v4;
  }
  while ( v4 );
  return v3;
}
