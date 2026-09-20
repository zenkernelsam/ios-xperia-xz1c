// sub_10010EA00 @ 0x10010ea00
__int64 __fastcall sub_10010EA00(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  unsigned int v9; // w9
  __int64 v10; // x20
  __int64 v11; // x9
  __int64 (__fastcall **v12)(int, int, int, int, int, int, int, int, __int64); // x10
  int v13; // w0
  __int64 v14; // x8
  __int64 v16; // [xsp+8h] [xbp-18h] BYREF

  v16 = 0;
  v9 = *(unsigned __int8 *)(*(_QWORD *)(a1 + 16) + 112LL);
  if ( v9 <= 0x29 )
  {
    if ( *(unsigned __int8 *)(*(_QWORD *)(a1 + 16) + 112LL) <= 0x26u )
    {
      switch ( v9 )
      {
        case '#':
          sub_100004484(a2, &v16, a2, (int)a3, 0, 0, 0, a1 + 173, a1 + 96);
          break;
        case '%':
          sub_100004288(a2, &v16, a2, (int)a3, 0, 0, 0, a1 + 173, a1 + 96);
          break;
        case '&':
          sub_1000049B8(a2, &v16, a2, (int)a3, 0, 0, 0, a1 + 173, a1 + 96);
          break;
      }
      goto LABEL_29;
    }
    switch ( v9 )
    {
      case '\'':
        crypto_aead_aes256gcm_encrypt(a2, &v16, a2, (int)a3, 0, 0);
        goto LABEL_29;
      case '(':
        if ( (a3 & 0x80000000) == 0 )
        {
          v10 = (unsigned int)a3;
          v11 = a1 + 96;
          v12 = off_1007E8060[0];
          goto LABEL_25;
        }
        break;
      case ')':
        if ( (a3 & 0x80000000) == 0 )
        {
          v10 = (unsigned int)a3;
          v11 = a1 + 96;
          v12 = off_1007E8068;
LABEL_25:
          v13 = (*v12)(a2, a2 + a3, 16, a2, v10, 0, 0, a1 + 173, v11);
          v14 = v10 + 16;
          if ( v13 )
            v14 = 0;
          v16 = v14;
          goto LABEL_29;
        }
        break;
      default:
        goto LABEL_29;
    }
    sodium_misuse(a1, a2, a3, a4, a5, a6, a7, a8);
  }
  if ( *(unsigned __int8 *)(*(_QWORD *)(a1 + 16) + 112LL) > 0x2Du )
  {
    if ( v9 == 46 )
    {
      rabbit128_poly1305_encrypt(a2, &v16, a2, (int)a3, 0, 0, a1 + 173, a1 + 96);
    }
    else if ( v9 == 47 )
    {
      deoxysii_encrypt(a2, &v16, a2, (int)a3, 0, 0, a1 + 173, a1 + 96);
    }
  }
  else if ( v9 - 43 >= 3 )
  {
    if ( v9 == 42 )
      aez384_encrypt(a2, &v16, a2, (int)a3, a1 + 173, a1 + 96);
  }
  else
  {
    lea_gcm_encrypt(a2, &v16, a2, (int)a3, 0, 0, a1 + 173, a1 + 96, *(unsigned __int8 *)(a1 + 28));
  }
LABEL_29:
  sub_10010E994(a1);
  return (unsigned int)v16;
}
