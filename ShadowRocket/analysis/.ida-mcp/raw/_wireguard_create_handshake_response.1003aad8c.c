// _wireguard_create_handshake_response @ 0x1003aad8c
__int64 __fastcall wireguard_create_handshake_response(__int64 a1, __int64 a2)
{
  uint32_t v4; // w8
  int v5; // w9
  __int64 v6; // x19
  int v8; // w0
  __int64 v9; // x21
  _BYTE v10[32]; // [xsp+8h] [xbp-88h] BYREF
  _BYTE v11[32]; // [xsp+28h] [xbp-68h] BYREF
  _BYTE v12[32]; // [xsp+48h] [xbp-48h] BYREF

  if ( *(_BYTE *)(a1 + 852) != 1 )
    goto LABEL_10;
  if ( (*(_BYTE *)(a1 + 853) & 1) != 0 )
    goto LABEL_10;
  sub_1002E7330(a1 + 864, 32);
  *(_BYTE *)(a1 + 864) &= 0xF8u;
  *(_BYTE *)(a1 + 895) = *(_BYTE *)(a1 + 895) & 0x3F | 0x40;
  if ( !(unsigned int)sub_1003AACA0(a2 + 12, a1 + 864) )
    goto LABEL_10;
  sub_1003AA5DC(a1 + 960, a1 + 960, a2 + 12);
  sub_1003AA53C(a1 + 928, a2 + 12, 32);
  sub_1002B8824(v11, a1 + 864, a1 + 896);
  if ( (unsigned int)sub_1002DC18C(v11, &unk_10060B500, 32)
    && (sub_1003AA5DC(a1 + 960, a1 + 960, v11),
        sub_1002B8824(v11, a1 + 864, a1 + 306),
        (unsigned int)sub_1002DC18C(v11, &unk_10060B500, 32)) )
  {
    sub_1003AA5DC(a1 + 960, a1 + 960, v11);
    sub_1003AA864(a1 + 960, v10, v12, a1 + 960, a1 + 338);
    sub_1003AA53C(a1 + 928, v10, 32);
    chacha20poly1305_encrypt(a2 + 44, 0, 0, a1 + 928, 32, 0, v12);
    sub_1003AA53C(a1 + 928, a2 + 44, 16);
    if ( *(_BYTE *)(a1 + 176) == 1 )
    {
      v5 = *(_DWORD *)(a1 + 188);
      v4 = *(_DWORD *)(a1 + 192);
      if ( v4 != v5 )
        v4 = *(_DWORD *)(a1 + 188) + arc4random_uniform(v4 - v5);
      *(_DWORD *)a2 = v4;
    }
    else
    {
      *(_BYTE *)a2 = 2;
      *(_BYTE *)(a2 + 1) = *(_BYTE *)(a1 + 169);
      *(_BYTE *)(a2 + 2) = *(_BYTE *)(a1 + 170);
      *(_BYTE *)(a2 + 3) = *(_BYTE *)(a1 + 171);
    }
    *(_DWORD *)(a2 + 8) = *(_DWORD *)(a1 + 860);
    v8 = sub_1003AACE4(a1);
    *(_DWORD *)(a2 + 4) = v8;
    *(_DWORD *)(a1 + 856) = v8;
    blake2s(a2 + 60, 16, a1 + 1065, 32, a2, 60);
    v9 = *(_QWORD *)(a1 + 992);
    if ( v9 && (wireguard_sys_now() - v9) >> 6 < 0x753 )
      blake2s(a2 + 76, 16, a1 + 1000, 16, a2, 76);
    else
      sub_1002DC078(a2 + 76, 16);
    v6 = 1;
  }
  else
  {
LABEL_10:
    v6 = 0;
  }
  sub_1002DC078(v12, 32);
  sub_1002DC078(v11, 32);
  sub_1002DC078(v10, 32);
  return v6;
}
