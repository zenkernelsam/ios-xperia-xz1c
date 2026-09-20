// sub_1001D20E8 @ 0x1001d20e8
__int64 __fastcall sub_1001D20E8(__int64 *a1, __int64 a2)
{
  __int64 v2; // x29
  __int64 v3; // x30
  int v4; // w8
  __int64 v5; // x0
  __int16 v7; // [xsp+Eh] [xbp-12h] BYREF
  __int64 v8; // [xsp+10h] [xbp-10h]
  __int64 v9; // [xsp+18h] [xbp-8h]

  v4 = *(unsigned __int8 *)(a1[1] + 112);
  if ( v4 == 8 )
  {
    v5 = *a1;
    if ( v5 )
      return sub_100267470(v5, *(_QWORD *)(a2 + 32), a2 + 16, *(_QWORD *)(a2 + 32), *(unsigned int *)(a2 + 16));
    return 1;
  }
  if ( v4 == 2 )
  {
    if ( *((unsigned __int8 *)a1 + 232) >= 0x10u )
    {
      v8 = v2;
      v9 = v3;
      v7 = bswap32(*(unsigned __int16 *)(a2 + 16)) >> 16;
      sub_1000C19F8(a2, &v7, 2, 0);
    }
    return 1;
  }
  return sub_1001D217C();
}
