// _wireguard_device_init @ 0x1003ab11c
__int64 __fastcall wireguard_device_init(char *a1, __int64 a2, __int64 a3, __int64 a4, __int16 a5, int a6)
{
  int v12; // w0
  char v13; // w8
  char *v14; // x0
  _QWORD v16[15]; // [xsp+0h] [xbp-C0h] BYREF

  if ( (byte_100802F40 & 1) == 0 )
  {
    byte_100802F40 = 1;
    blake2s_init(v16, 32, 0, 0);
    blake2s_update(v16, "Noise_IKpsk2_25519_ChaChaPoly_BLAKE2s", 37);
    blake2s_final(v16, &xmmword_100802F00);
    blake2s_init(v16, 32, 0, 0);
    blake2s_update(v16, &xmmword_100802F00, 32);
    blake2s_update(v16, "WireGuard v1 zx2c4 Jason@zx2c4.com", 34);
    blake2s_final(v16, &xmmword_100802F20);
  }
  bzero(a1, 0x4A8u);
  *((_DWORD *)a1 + 43) = a6 & 0xFFFFFF;
  v16[0] = 32;
  if ( !(unsigned int)wireguard_base64_decode(a2, a1 + 32, v16) )
    goto LABEL_8;
  a1[32] &= 0xF8u;
  a1[63] = a1[63] & 0x3F | 0x40;
  v12 = sub_1003AACA0(a1, a1 + 32);
  a1[1184] = v12;
  if ( !v12 )
  {
    v14 = a1 + 32;
    goto LABEL_10;
  }
  sub_1002E7330(a1 + 64, 32);
  *((_QWORD *)a1 + 12) = wireguard_sys_now();
  sub_1003AB540(a1 + 136, a1, "mac1----cookie--\t");
  sub_1003AB540(a1 + 104, a1, "cookie--\t");
  v16[0] = 32;
  if ( (unsigned int)wireguard_base64_decode(a3, a1 + 306, v16) )
  {
    if ( a4 )
    {
      v16[0] = 32;
      if ( (wireguard_base64_decode(a4, a1 + 338, v16) & 1) == 0 )
        goto LABEL_8;
    }
    else
    {
      sub_1002DC078(a1 + 338, 32);
    }
    if ( (unsigned int)sub_1002B8824(a1 + 370, a1 + 32, a1 + 306) == 1 )
    {
      *((_OWORD *)a1 + 61) = 0u;
      *((_OWORD *)a1 + 62) = 0u;
      *(_OWORD *)(a1 + 948) = 0u;
      *(_OWORD *)(a1 + 964) = 0u;
      *(_OWORD *)(a1 + 916) = 0u;
      *(_OWORD *)(a1 + 932) = 0u;
      *(_OWORD *)(a1 + 884) = 0u;
      *(_OWORD *)(a1 + 900) = 0u;
      *(_OWORD *)(a1 + 852) = 0u;
      *(_OWORD *)(a1 + 868) = 0u;
      a1[852] = 0;
      a1[289] = 1;
      *((_WORD *)a1 + 152) = a5;
      *((_QWORD *)a1 + 126) = 0;
      sub_1003AB540(a1 + 1065, a1 + 306, "mac1----cookie--\t");
      sub_1003AB540(a1 + 1033, a1 + 306, "cookie--\t");
      a1[288] = 1;
      goto LABEL_11;
    }
    v14 = a1 + 370;
LABEL_10:
    sub_1002DC078(v14, 32);
LABEL_11:
    a1[176] = 0;
    *((_DWORD *)a1 + 70) = 500;
    *((_QWORD *)a1 + 37) = a1;
    v13 = a1[1184];
    return v13 & 1;
  }
LABEL_8:
  v13 = 0;
  return v13 & 1;
}
