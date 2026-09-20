// _chacha20poly1305_decrypt @ 0x1003930a4
__int64 __fastcall chacha20poly1305_decrypt(
        __int64 a1,
        __int64 a2,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7)
{
  unsigned __int64 v7; // x22
  int v11; // w24
  __int64 v14; // x23
  __int64 v16; // [xsp+0h] [xbp-290h] BYREF
  __int64 v17; // [xsp+8h] [xbp-288h]
  _QWORD v18[5]; // [xsp+10h] [xbp-280h] BYREF
  _BYTE v19[16]; // [xsp+38h] [xbp-258h] BYREF
  _BYTE v20[512]; // [xsp+48h] [xbp-248h] BYREF

  memset(v18, 0, 32);
  v16 = 0;
  v17 = 0;
  v7 = a3 - 16;
  if ( a3 < 0x10 )
    goto LABEL_3;
  v11 = a3;
  v17 = a6;
  sub_1002ABF3C(v18, v18, 32, a7, &v16);
  sub_1002E5B48(v20, v18);
  sub_1002DC078(v18, 32);
  sub_1002E5D3C(v20, a4, a5);
  sub_1002E5D3C(v20, &unk_10060AC50, (((_DWORD)a5 + 15) & 0xFFFFFFF0) - a5);
  sub_1002E5D3C(v20, a2, v7);
  sub_1002E5D3C(v20, &unk_10060AC50, ((v11 - 1) & 0xFFFFFFF0) - v7);
  v18[0] = a5;
  sub_1002E5D3C(v20, v18, 8);
  v18[0] = v7;
  sub_1002E5D3C(v20, v18, 8);
  sub_1002E6674(v20, v19);
  if ( (unsigned int)sub_1002DC18C(v19, a2 + v7, 16) )
  {
LABEL_3:
    v14 = 0;
  }
  else
  {
    v14 = 1;
    v16 = 1;
    sub_1002ABF3C(a1, a2, (unsigned int)v7, a7, &v16);
  }
  sub_1002DC078(v18, 32);
  sub_1002DC078(&v16, 16);
  sub_1002DC078(v20, 512);
  sub_1002DC078(v19, 16);
  return v14;
}
