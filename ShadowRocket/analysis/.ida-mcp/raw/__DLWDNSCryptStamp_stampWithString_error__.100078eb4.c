// +[DLWDNSCryptStamp stampWithString:error:] @ 0x100078eb4
DLWDNSCryptStamp *__cdecl +[DLWDNSCryptStamp stampWithString:error:](id a1, SEL a2, id a3, id *a4)
{
  int v4; // w24
  id v5; // x19
  void *v6; // x20
  void *v7; // x0
  void *v8; // x21
  void *v9; // x24
  NSCharacterSet *v10; // x22
  NSCharacterSet *v11; // x21
  void *v12; // x22
  void *v13; // x25
  __CFString *v14; // x2
  _BYTE *v15; // x27
  char *v16; // x0
  unsigned __int64 v17; // x26
  __int64 v18; // x8
  __int64 v19; // x28
  unsigned __int8 *v20; // x9
  unsigned int v21; // t1
  unsigned __int64 v23; // x25
  bool v24; // cf
  __CFString *v26; // x2
  void *v27; // x23
  unsigned __int64 v28; // x8
  __int64 v29; // x9
  void *v30; // x27
  char *v31; // x0
  __int64 v32; // x1
  char *v33; // x25
  __CFString *v34; // x2
  NSData *v35; // x26
  char *v36; // x0
  char *v37; // x25
  __int64 v38; // x1
  NSCharacterSet *v39; // x25
  NSCharacterSet *v40; // x26
  char *v41; // x25
  void *v42; // x0
  __int64 v43; // x26
  NSCharacterSet *v44; // x23
  NSCharacterSet *v45; // x0
  NSCharacterSet *v46; // x0
  void *v47; // x26
  void *v48; // x25
  unsigned int v49; // [xsp+4h] [xbp-8Ch]
  id v50; // [xsp+8h] [xbp-88h]
  NSCharacterSet *v51; // [xsp+10h] [xbp-80h]
  NSData *v52; // [xsp+18h] [xbp-78h]
  id v53; // [xsp+20h] [xbp-70h]
  void *v54; // [xsp+28h] [xbp-68h]
  _BYTE v55[16]; // [xsp+30h] [xbp-60h] BYREF

  v4 = (int)a4;
  v5 = objc_retain(a3);
  if ( ((unsigned int)objc_msgSend(v5, "hasPrefix:", CFSTR("sdns://")) & 1) != 0 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "substringFromIndex:", 7));
    v7 = objc_msgSend(v6, "rangeOfString:", CFSTR("#"));
    if ( v7 != (void *)0x7FFFFFFFFFFFFFFFLL )
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "substringToIndex:", v7));
      objc_release(v6);
      v6 = v8;
    }
    if ( !objc_msgSend(v6, "length") || ((unsigned __int64)objc_msgSend(v6, "length") & 3) == 1 )
    {
      sub_1000796BC(v4, 1, CFSTR("Invalid DNS stamp encoding"));
      v9 = 0;
LABEL_23:
      objc_release(v6);
      goto LABEL_24;
    }
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSCharacterSet characterSetWithCharactersInString:](
              &OBJC_CLASS___NSCharacterSet,
              "characterSetWithCharactersInString:",
              CFSTR("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_")));
    v11 = objc_retainAutoreleasedReturnValue(-[NSCharacterSet invertedSet](v10, "invertedSet"));
    objc_release(v10);
    if ( objc_msgSend(v6, "rangeOfCharacterFromSet:", v11) != (void *)0x7FFFFFFFFFFFFFFFLL )
    {
      sub_1000796BC(v4, 1, CFSTR("Invalid character in DNS stamp"));
      v9 = 0;
LABEL_22:
      objc_release(v11);
      goto LABEL_23;
    }
    v12 = objc_msgSend(v6, "mutableCopy");
    objc_msgSend(
      v12,
      "replaceOccurrencesOfString:withString:options:range:",
      CFSTR("-"),
      CFSTR("+"),
      0,
      0,
      objc_msgSend(v12, "length"));
    objc_msgSend(
      v12,
      "replaceOccurrencesOfString:withString:options:range:",
      CFSTR("_"),
      CFSTR("/"),
      0,
      0,
      objc_msgSend(v12, "length"));
    while ( ((unsigned __int64)objc_msgSend(v12, "length") & 3) != 0 )
      objc_msgSend(v12, "appendString:", CFSTR("="));
    v13 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSData), "initWithBase64EncodedString:options:", v12, 0);
    if ( (unsigned __int64)objc_msgSend(v13, "length") <= 0x2B )
    {
      v14 = CFSTR("DNSCrypt stamp is too short");
LABEL_20:
      sub_1000796BC(v4, 1, v14);
      v9 = 0;
LABEL_21:
      objc_release(v13);
      objc_release(v12);
      goto LABEL_22;
    }
    v15 = objc_msgSend(objc_retainAutorelease(v13), "bytes");
    v16 = (char *)objc_msgSend(v13, "length");
    if ( *v15 != 1 )
    {
      v14 = CFSTR("DNS stamp is not a DNSCrypt stamp");
      goto LABEL_20;
    }
    v17 = (unsigned __int64)v16;
    v18 = 0;
    v19 = 0;
    v20 = v15 + 1;
    do
    {
      v21 = *v20++;
      v19 |= (unsigned __int64)v21 << v18;
      v18 += 8;
    }
    while ( v18 != 64 );
    if ( (unsigned __int64)v16 < 0xA )
    {
      v14 = CFSTR("DNSCrypt stamp has no address");
      goto LABEL_20;
    }
    v54 = v13;
    v23 = (unsigned __int8)v15[9];
    if ( v15[9] )
      v24 = (unsigned __int64)(v16 - 10) >= v23;
    else
      v24 = 0;
    if ( !v24 )
    {
      sub_1000796BC(v4, 1, CFSTR("Invalid DNSCrypt server address"));
      v9 = 0;
      v13 = v54;
      goto LABEL_21;
    }
    v53 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithBytes:length:encoding:", v15 + 10, v23, 4);
    if ( v23 + 10 >= v17 )
    {
      v26 = CFSTR("DNSCrypt stamp has no provider key");
      goto LABEL_37;
    }
    if ( v15[v23 + 10] != 32 || v17 - (v23 + 11) <= 0x1F )
    {
      v26 = CFSTR("DNSCrypt provider key must be 32 bytes");
LABEL_37:
      sub_1000796BC(v4, 1, v26);
      v9 = 0;
      v27 = v53;
      v13 = v54;
LABEL_81:
      objc_release(v27);
      goto LABEL_21;
    }
    v52 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v15[v23 + 11], 32));
    v28 = v23 + 43;
    if ( v23 + 43 >= v17 )
    {
      v34 = CFSTR("DNSCrypt stamp has no provider name");
    }
    else
    {
      v29 = (unsigned __int8)v15[v28];
      if ( v15[v28] && v17 - (v23 + 44) == v29 )
      {
        v30 = objc_msgSend(
                objc_alloc((Class)&OBJC_CLASS___NSString),
                "initWithBytes:length:encoding:",
                &v15[v23 + 44],
                v29,
                4);
        v27 = v53;
        if ( !objc_msgSend(v53, "length") || !objc_msgSend(v30, "length") )
        {
          sub_1000796BC(v4, 1, CFSTR("DNSCrypt stamp contains invalid UTF-8"));
          v9 = 0;
          v13 = v54;
LABEL_78:
          v35 = v52;
          goto LABEL_79;
        }
        v49 = (unsigned int)objc_msgSend(v53, "hasPrefix:", CFSTR("["));
        if ( v49 )
        {
          v31 = (char *)objc_msgSend(v53, "rangeOfString:", CFSTR("]"));
          if ( (unsigned __int64)v31 < 2 || (v33 = v31, v31 == (char *)0x7FFFFFFFFFFFFFFFLL) )
          {
            sub_1000796BC(v4, 1, CFSTR("Invalid bracketed IPv6 address"));
LABEL_77:
            v9 = 0;
            v27 = v53;
            v13 = v54;
            goto LABEL_78;
          }
          v43 = v32;
          v50 = objc_retainAutoreleasedReturnValue(objc_msgSend(v53, "substringWithRange:", 1, v31 - 1));
          v44 = objc_retainAutoreleasedReturnValue(objc_msgSend(v53, "substringFromIndex:", &v33[v43]));
          if ( -[NSCharacterSet length](v44, "length") )
          {
            if ( !(unsigned int)-[NSCharacterSet hasPrefix:](v44, "hasPrefix:", CFSTR(":"))
              || -[NSCharacterSet length](v44, "length") == (void *)1 )
            {
              sub_1000796BC(v4, 1, CFSTR("Invalid DNSCrypt server port"));
              v45 = v44;
LABEL_75:
              objc_release(v45);
              v42 = v50;
              goto LABEL_76;
            }
            v51 = objc_retainAutoreleasedReturnValue(-[NSCharacterSet substringFromIndex:](v44, "substringFromIndex:", 1));
          }
          else
          {
            v51 = 0;
          }
          v47 = objc_retainAutoreleasedReturnValue(objc_msgSend(v50, "componentsSeparatedByString:", CFSTR("%")));
          v48 = objc_retainAutoreleasedReturnValue(objc_msgSend(v47, "firstObject"));
          objc_release(v47);
          if ( inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(v48), "UTF8String"), v55) != 1 )
          {
            sub_1000796BC(v4, 1, CFSTR("Invalid IPv6 address in DNSCrypt stamp"));
            objc_release(v48);
            v46 = v44;
            goto LABEL_74;
          }
          objc_release(v48);
          objc_release(v44);
        }
        else
        {
          v36 = (char *)objc_msgSend(v53, "rangeOfString:options:", CFSTR(":"), 4);
          if ( v36 == (char *)0x7FFFFFFFFFFFFFFFLL )
          {
            v50 = objc_retain(v53);
            v51 = 0;
          }
          else
          {
            v37 = v36;
            v50 = objc_retainAutoreleasedReturnValue(objc_msgSend(v53, "substringToIndex:", v36));
            v51 = objc_retainAutoreleasedReturnValue(objc_msgSend(v53, "substringFromIndex:", v37 + 1));
          }
          if ( !objc_msgSend(v50, "length")
            || inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v50), "UTF8String"), v55) != 1 )
          {
            sub_1000796BC(v4, 1, CFSTR("DNSCrypt stamp address must be an IP address"));
            objc_release(v51);
            v42 = v50;
LABEL_76:
            objc_release(v42);
            goto LABEL_77;
          }
        }
        if ( !v51 )
        {
          LOWORD(v41) = 443;
          goto LABEL_68;
        }
        v39 = objc_retainAutoreleasedReturnValue(+[NSCharacterSet decimalDigitCharacterSet](&OBJC_CLASS___NSCharacterSet, "decimalDigitCharacterSet"));
        v40 = objc_retainAutoreleasedReturnValue(-[NSCharacterSet invertedSet](v39, "invertedSet"));
        objc_release(v39);
        v41 = (char *)-[NSCharacterSet integerValue](v51, "integerValue");
        if ( -[NSCharacterSet length](v51, "length")
          && -[NSCharacterSet rangeOfCharacterFromSet:](v51, "rangeOfCharacterFromSet:", v40) == (void *)0x7FFFFFFFFFFFFFFFLL
          && (unsigned __int64)(v41 - 0x10000) >= 0xFFFFFFFFFFFF0001LL )
        {
          objc_release(v40);
LABEL_68:
          v9 = (void *)objc_opt_new(&OBJC_CLASS___DLWDNSCryptStamp, v38);
          objc_msgSend(v9, "setHost:", v50);
          objc_msgSend(v9, "setPort:", (unsigned __int16)v41);
          objc_msgSend(v9, "setProviderName:", v30);
          v35 = v52;
          objc_msgSend(v9, "setProviderPublicKey:", v52);
          objc_msgSend(v9, "setProperties:", v19);
          objc_msgSend(v9, "setIsIPv4:", v49 ^ 1);
          objc_msgSend(v9, "setIsIPv6:", v49);
          objc_release(v51);
          objc_release(v50);
          v27 = v53;
          v13 = v54;
LABEL_79:
          objc_release(v30);
          goto LABEL_80;
        }
        sub_1000796BC(v4, 1, CFSTR("Invalid DNSCrypt server port"));
        v46 = v40;
LABEL_74:
        objc_release(v46);
        v45 = v51;
        goto LABEL_75;
      }
      v34 = CFSTR("Invalid DNSCrypt provider name");
    }
    sub_1000796BC(v4, 1, v34);
    v9 = 0;
    v27 = v53;
    v13 = v54;
    v35 = v52;
LABEL_80:
    objc_release(v35);
    goto LABEL_81;
  }
  sub_1000796BC(v4, 1, CFSTR("DNSCrypt stamp must start with sdns://"));
  v9 = 0;
LABEL_24:
  objc_release(v5);
  return (DLWDNSCryptStamp *)objc_autoreleaseReturnValue(v9);
}
