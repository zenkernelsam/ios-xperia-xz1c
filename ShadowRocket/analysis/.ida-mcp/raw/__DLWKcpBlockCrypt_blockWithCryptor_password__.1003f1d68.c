// +[DLWKcpBlockCrypt blockWithCryptor:password:] @ 0x1003f1d68
id __cdecl +[DLWKcpBlockCrypt blockWithCryptor:password:](id a1, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x20
  DLWKcpXorBlockCrypt *v7; // x0
  __objc2_class *v8; // x0
  __objc2_class *v9; // x0
  id v10; // x2
  __int64 v11; // x3
  __objc2_class *v12; // x0
  __objc2_class *v13; // x0
  DLWKcpXorBlockCrypt *v14; // x21

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  if ( !(unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("xor")) )
  {
    if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("blowfish")) )
    {
      v8 = &OBJC_CLASS___DLWKcpBlowfishBlockCrypt;
LABEL_5:
      v9 = -[__objc2_class alloc](v8, "alloc");
      v10 = v6;
      v11 = 32;
LABEL_12:
      v7 = -[__objc2_class initWithPassword:keySize:](v9, "initWithPassword:keySize:", v10, v11);
      goto LABEL_13;
    }
    if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("3des")) )
    {
      v12 = &OBJC_CLASS___DLWKcp3DesBlockCrypt;
      goto LABEL_8;
    }
    if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("aes-128")) )
    {
      v13 = &OBJC_CLASS___DLWKcpAesBlockCrypt;
    }
    else
    {
      if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("aes-192")) )
      {
        v12 = &OBJC_CLASS___DLWKcpAesBlockCrypt;
        goto LABEL_8;
      }
      if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("cast5")) )
      {
        v13 = &OBJC_CLASS___DLWKcpCast5BlockCrypt;
      }
      else if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("xtea")) )
      {
        v13 = &OBJC_CLASS___DLWKcpXTeaBlockCrypt;
      }
      else if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("tea")) )
      {
        v13 = &OBJC_CLASS___DLWKcpTeaBlockCrypt;
      }
      else
      {
        if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("salsa20")) )
        {
          v8 = &OBJC_CLASS___DLWKcpSalsa20BlockCrypt;
          goto LABEL_5;
        }
        if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("twofish")) )
        {
          v8 = &OBJC_CLASS___DLWKcpTwofishBlockCrypt;
          goto LABEL_5;
        }
        if ( (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("aes")) )
        {
          v8 = &OBJC_CLASS___DLWKcpAesBlockCrypt;
          goto LABEL_5;
        }
        if ( !(unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("aes-128-gcm")) )
        {
          if ( !(unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("aes-192-gcm")) )
          {
            if ( !(unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("aes-256-gcm")) )
            {
              v14 = 0;
              goto LABEL_14;
            }
            v8 = &OBJC_CLASS___DLWKcpAes256GcmBlockCrypt;
            goto LABEL_5;
          }
          v12 = &OBJC_CLASS___DLWKcpAes192GcmBlockCrypt;
LABEL_8:
          v9 = -[__objc2_class alloc](v12, "alloc");
          v10 = v6;
          v11 = 24;
          goto LABEL_12;
        }
        v13 = &OBJC_CLASS___DLWKcpAes128GcmBlockCrypt;
      }
    }
    v9 = -[__objc2_class alloc](v13, "alloc");
    v10 = v6;
    v11 = 16;
    goto LABEL_12;
  }
  v7 = -[DLWKcpXorBlockCrypt initWithPassword:](
         +[DLWKcpXorBlockCrypt alloc](&OBJC_CLASS___DLWKcpXorBlockCrypt, "alloc"),
         "initWithPassword:",
         v6);
LABEL_13:
  v14 = v7;
LABEL_14:
  objc_release(v6);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v14);
}
