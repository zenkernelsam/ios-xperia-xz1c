// _wireguard_create_cookie_reply @ 0x1003ab018
__int64 __fastcall wireguard_create_cookie_reply(__int64 a1, __int64 a2, __int64 a3, int a4, __int64 a5, __int64 a6)
{
  uint32_t v12; // w8
  int v13; // w9
  _BYTE v15[16]; // [xsp+8h] [xbp-48h] BYREF

  if ( *(_BYTE *)(a1 + 176) == 1 )
  {
    v13 = *(_DWORD *)(a1 + 196);
    v12 = *(_DWORD *)(a1 + 200);
    if ( v12 != v13 )
      v12 = *(_DWORD *)(a1 + 196) + arc4random_uniform(v12 - v13);
    *(_DWORD *)a2 = v12;
  }
  else
  {
    *(_BYTE *)a2 = 3;
    *(_BYTE *)(a2 + 1) = *(_BYTE *)(a1 + 169);
    *(_BYTE *)(a2 + 2) = *(_BYTE *)(a1 + 170);
    *(_BYTE *)(a2 + 3) = *(_BYTE *)(a1 + 171);
  }
  *(_DWORD *)(a2 + 4) = a4;
  sub_1002E7330(a2 + 8, 24);
  sub_1003A9DDC(a1, v15, a5, a6);
  return xchacha20poly1305_encrypt(a2 + 32, v15, 16, a3, 16, a2 + 8, a1 + 104);
}
