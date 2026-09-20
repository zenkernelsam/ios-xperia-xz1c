// _wireguard_create_handshake_initiation @ 0x1003aaa10
__int64 __fastcall wireguard_create_handshake_initiation(__int64 a1, __int64 a2)
{
  __int128 v4; // q1
  __int128 v5; // q1
  uint32_t v6; // w8
  int v7; // w9
  __int64 v8; // x19
  int v9; // w0
  __int64 v10; // x21
  _BYTE v12[32]; // [xsp+Ch] [xbp-74h] BYREF
  _BYTE v13[32]; // [xsp+2Ch] [xbp-54h] BYREF
  _BYTE v14[12]; // [xsp+4Ch] [xbp-34h] BYREF

  v4 = xmmword_100802F10;
  *(_OWORD *)(a1 + 960) = xmmword_100802F00;
  *(_OWORD *)(a1 + 976) = v4;
  v5 = xmmword_100802F30;
  *(_OWORD *)(a1 + 928) = xmmword_100802F20;
  *(_OWORD *)(a1 + 944) = v5;
  sub_1003AA53C(a1 + 928, a1 + 306, 32);
  sub_1002E7330(a1 + 864, 32);
  *(_BYTE *)(a1 + 864) &= 0xF8u;
  *(_BYTE *)(a1 + 895) = *(_BYTE *)(a1 + 895) & 0x3F | 0x40;
  if ( (unsigned int)sub_1003AACA0(a2 + 8, a1 + 864)
    && (sub_1003AA5DC(a1 + 960, a1 + 960, a2 + 8),
        sub_1003AA53C(a1 + 928, a2 + 8, 32),
        sub_1002B8824(v12, a1 + 864, a1 + 306),
        (unsigned int)sub_1002DC18C(v12, &unk_10060B500, 32)) )
  {
    sub_1003AA1CC(a1 + 960, v13, a1 + 960, v12, 32);
    chacha20poly1305_encrypt(a2 + 40, a1, 32, a1 + 928, 32, 0, v13);
    sub_1003AA53C(a1 + 928, a2 + 40, 48);
    sub_1003AA1CC(a1 + 960, v13, a1 + 960, a1 + 370, 32);
    wireguard_tai64n_now((__int64)v14);
    chacha20poly1305_encrypt(a2 + 88, v14, 12, a1 + 928, 32, 0, v13);
    sub_1003AA53C(a1 + 928, a2 + 88, 28);
    if ( *(_BYTE *)(a1 + 176) == 1 )
    {
      v7 = *(_DWORD *)(a1 + 180);
      v6 = *(_DWORD *)(a1 + 184);
      if ( v6 != v7 )
        v6 = *(_DWORD *)(a1 + 180) + arc4random_uniform(v6 - v7);
      *(_DWORD *)a2 = v6;
    }
    else
    {
      *(_BYTE *)a2 = 1;
      *(_BYTE *)(a2 + 1) = *(_BYTE *)(a1 + 169);
      *(_BYTE *)(a2 + 2) = *(_BYTE *)(a1 + 170);
      *(_BYTE *)(a2 + 3) = *(_BYTE *)(a1 + 171);
    }
    v9 = sub_1003AACE4(a1);
    *(_DWORD *)(a2 + 4) = v9;
    *(_WORD *)(a1 + 852) = 257;
    *(_DWORD *)(a1 + 856) = v9;
    blake2s(a2 + 116, 16, a1 + 1065, 32, a2, 116);
    v10 = *(_QWORD *)(a1 + 992);
    if ( v10 && (wireguard_sys_now() - v10) >> 6 < 0x753 )
      blake2s(a2 + 132, 16, a1 + 1000, 16, a2, 132);
    else
      sub_1002DC078(a2 + 132, 16);
    v8 = 1;
  }
  else
  {
    v8 = 0;
  }
  sub_1002DC078(v13, 32);
  sub_1002DC078(v12, 32);
  return v8;
}
