// sub_10010EC78 @ 0x10010ec78
__int64 __fastcall sub_10010EC78(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  unsigned int v10; // w8
  unsigned __int64 v11; // x21
  __int64 v12; // x8
  __int64 v13; // x0
  __int64 (__fastcall **v14)(int, int, int, int, int, int, int, int, __int64); // x9
  int v15; // w0
  unsigned __int64 v16; // x8
  unsigned __int64 v18; // [xsp+8h] [xbp-28h] BYREF

  v18 = 0;
  v10 = *(unsigned __int8 *)(*(_QWORD *)(a1 + 16) + 112LL);
  if ( v10 <= 0x29 )
  {
    if ( *(unsigned __int8 *)(*(_QWORD *)(a1 + 16) + 112LL) <= 0x26u )
    {
      switch ( v10 )
      {
        case '#':
          sub_100004484(
            *(_QWORD *)(a2 + 32),
            &v18,
            *(_QWORD *)(a2 + 32),
            *(_QWORD *)(a2 + 16),
            0,
            0,
            0,
            a1 + 173,
            a1 + 96);
          break;
        case '%':
          sub_100004288(
            *(_QWORD *)(a2 + 32),
            &v18,
            *(_QWORD *)(a2 + 32),
            *(_QWORD *)(a2 + 16),
            0,
            0,
            0,
            a1 + 173,
            a1 + 96);
          break;
        case '&':
          sub_1000049B8(
            *(_QWORD *)(a2 + 32),
            &v18,
            *(_QWORD *)(a2 + 32),
            *(_QWORD *)(a2 + 16),
            0,
            0,
            0,
            a1 + 173,
            a1 + 96);
          break;
      }
      goto LABEL_29;
    }
    switch ( v10 )
    {
      case '\'':
        crypto_aead_aes256gcm_encrypt(*(_QWORD *)(a2 + 32), &v18, *(_QWORD *)(a2 + 32), *(_QWORD *)(a2 + 16), 0, 0);
        goto LABEL_29;
      case '(':
        v11 = *(_QWORD *)(a2 + 16);
        if ( !(v11 >> 61) )
        {
          v12 = a1 + 96;
          v13 = *(_QWORD *)(a2 + 32);
          v14 = off_1007E8060[0];
          goto LABEL_25;
        }
        break;
      case ')':
        v11 = *(_QWORD *)(a2 + 16);
        if ( !(v11 >> 61) )
        {
          v12 = a1 + 96;
          v13 = *(_QWORD *)(a2 + 32);
          v14 = off_1007E8068;
LABEL_25:
          v15 = (*v14)(v13, v13 + v11, 16, v13, v11, 0, 0, a1 + 173, v12);
          v16 = v11 + 16;
          if ( v15 )
            v16 = 0;
          v18 = v16;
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
    if ( v10 == 46 )
    {
      rabbit128_poly1305_encrypt(
        *(_QWORD *)(a2 + 32),
        &v18,
        *(_QWORD *)(a2 + 32),
        *(_QWORD *)(a2 + 16),
        0,
        0,
        a1 + 173,
        a1 + 96);
    }
    else if ( v10 == 47 )
    {
      deoxysii_encrypt(*(_QWORD *)(a2 + 32), &v18, *(_QWORD *)(a2 + 32), *(_QWORD *)(a2 + 16), 0, 0, a1 + 173, a1 + 96);
    }
  }
  else if ( v10 - 43 >= 3 )
  {
    if ( v10 == 42 )
      aez384_encrypt(*(_QWORD *)(a2 + 32), &v18, *(_QWORD *)(a2 + 32), *(_QWORD *)(a2 + 16), a1 + 173, a1 + 96);
  }
  else
  {
    lea_gcm_encrypt(
      *(_QWORD *)(a2 + 32),
      &v18,
      *(_QWORD *)(a2 + 32),
      *(_QWORD *)(a2 + 16),
      0,
      0,
      a1 + 173,
      a1 + 96,
      *(unsigned __int8 *)(a1 + 28));
  }
LABEL_29:
  *(_QWORD *)(a2 + 16) = v18;
  sub_10010E994(a1);
  return 0;
}
