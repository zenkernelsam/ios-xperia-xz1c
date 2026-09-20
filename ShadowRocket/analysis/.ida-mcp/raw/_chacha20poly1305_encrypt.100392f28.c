// _chacha20poly1305_encrypt @ 0x100392f28
__int64 __fastcall chacha20poly1305_encrypt(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7)
{
  _QWORD v14[2]; // [xsp+0h] [xbp-280h] BYREF
  _QWORD v15[5]; // [xsp+10h] [xbp-270h] BYREF
  _BYTE v16[512]; // [xsp+38h] [xbp-248h] BYREF

  memset(v15, 0, 32);
  v14[0] = 0;
  v14[1] = a6;
  sub_1002ABF3C(v15, v15, 32, a7, v14);
  sub_1002E5B48(v16, v15);
  v14[0] = 1;
  sub_1002ABF3C(a1, a2, (unsigned int)a3, a7, v14);
  sub_1002DC078(v15, 32);
  sub_1002E5D3C(v16, a4, a5);
  sub_1002E5D3C(v16, &unk_10060AC50, (((_DWORD)a5 + 15) & 0xFFFFFFF0) - a5);
  sub_1002E5D3C(v16, a1, a3);
  sub_1002E5D3C(v16, &unk_10060AC50, (((_DWORD)a3 + 15) & 0xFFFFFFF0) - a3);
  v15[0] = a5;
  sub_1002E5D3C(v16, v15, 8);
  v15[0] = a3;
  sub_1002E5D3C(v16, v15, 8);
  sub_1002E6674(v16, a1 + a3);
  sub_1002DC078(v16, 512);
  return sub_1002DC078(v15, 32);
}
