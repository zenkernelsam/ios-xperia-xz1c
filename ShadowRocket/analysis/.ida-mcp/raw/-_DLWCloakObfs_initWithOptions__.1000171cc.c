// -[DLWCloakObfs initWithOptions:] @ 0x1000171cc
DLWCloakObfs *__cdecl -[DLWCloakObfs initWithOptions:](DLWCloakObfs *self, SEL a2, id a3)
{
  id v4; // x19
  DLWCloakObfs *v5; // x20
  void *v6; // x21
  float v7; // s0
  double v8; // d0
  void *v9; // x22
  NSData *v10; // x21
  void *v11; // x23
  NSData *v12; // x25
  void *v13; // x23
  void *v14; // x24
  void *v15; // x22
  void *v16; // x26
  __int64 v17; // x0
  void *v18; // x27
  __int64 v19; // x27
  __int64 v20; // x0
  __int64 v21; // x0
  __int64 v22; // x27
  __int64 v23; // x0
  DLWCloakObfs *v24; // x0
  __int64 v25; // x2
  void *v26; // x27
  unsigned int v27; // w28
  void *v28; // x27
  unsigned int v29; // w28
  DLWCloakObfs *v30; // x0
  __int64 v31; // x2
  void *v32; // x27
  unsigned int v33; // w28
  NSMutableDictionary *v34; // x27
  NSData *v35; // x27
  void *v36; // x27
  unsigned __int64 v37; // x0
  __int64 v38; // x2
  void *v39; // x27
  void *v40; // x0
  __int64 v41; // x2
  NSDate *v42; // x27
  double v43; // d0
  unsigned __int64 v44; // x22
  NSData *v45; // x27
  NSData *v46; // x27
  NSData *v47; // x27
  char *v48; // x0
  int v49; // w28
  NSMutableData *v50; // x27
  NSData *v51; // x28
  void *v52; // x25
  void *v53; // x27
  NSData *v55; // [xsp+0h] [xbp-180h]
  id v56; // [xsp+10h] [xbp-170h]
  __int16 v57; // [xsp+1Eh] [xbp-162h] BYREF
  objc_super v58; // [xsp+20h] [xbp-160h] BYREF
  __int128 v59; // [xsp+30h] [xbp-150h] BYREF
  _OWORD v60[2]; // [xsp+40h] [xbp-140h] BYREF
  _BYTE v61[32]; // [xsp+68h] [xbp-118h] BYREF
  __int64 v62; // [xsp+88h] [xbp-F8h] BYREF
  __int64 v63; // [xsp+98h] [xbp-E8h] BYREF
  __int64 v64; // [xsp+A8h] [xbp-D8h] BYREF
  int v65; // [xsp+B0h] [xbp-D0h]
  _BYTE v66[32]; // [xsp+B8h] [xbp-C8h] BYREF
  __int64 v67; // [xsp+D8h] [xbp-A8h] BYREF
  int v68; // [xsp+E0h] [xbp-A0h]
  _BYTE __buf[32]; // [xsp+F8h] [xbp-88h] BYREF

  v4 = objc_retain(a3);
  v58.receiver = self;
  v58.super_class = (Class)&OBJC_CLASS___DLWCloakObfs;
  v5 = -[DLWCloakObfs init](&v58, "init");
  if ( !v5 )
    goto LABEL_27;
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("streamTimeout")));
  objc_msgSend(v6, "floatValue");
  -[DLWCloakObfs setStreamTimeout:](v5, "setStreamTimeout:", v7);
  objc_release(v6);
  -[DLWCloakObfs streamTimeout](v5, "streamTimeout");
  if ( v8 <= 0.0 )
    -[DLWCloakObfs setStreamTimeout:](v5, "setStreamTimeout:", 300.0);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("uid")));
  v10 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBase64String:](&OBJC_CLASS___NSData, "dataWithBase64String:", v9));
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("publicKey")));
  v12 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBase64String:](&OBJC_CLASS___NSData, "dataWithBase64String:", v11));
  objc_release(v11);
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("serverName")));
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("proxyMethod")));
  v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("decryptionMethod")));
  v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("alternativeNames")));
  v17 = objc_opt_class(&OBJC_CLASS___NSArray);
  if ( (objc_opt_isKindOfClass(v16, v17) & 1) != 0 && (unsigned __int64)objc_msgSend(v16, "count") >= 2 )
  {
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "objectAtIndexedSubscript:", arc4random_uniform((uint32_t)objc_msgSend(v16, "count"))));
    objc_release(v13);
    v13 = v18;
  }
  -[DLWCloakObfs setServerName:](v5, "setServerName:", v13);
  if ( (unsigned int)objc_msgSend(v15, "isEqualToString:", CFSTR("aes-gcm")) )
  {
    v19 = sub_100265F9C(-[DLWCloakObfs setAeadMethod:](v5, "setAeadMethod:", 1));
    v5->encryption = (evp_cipher_ctx_st *)v19;
    v20 = sub_100267ADC();
    sub_100266724(v19, v20, 0, 0, 0);
    v21 = sub_10026651C(v5->encryption, 9, 12, 0);
    v22 = sub_100265F9C(v21);
    v5->decryption = (evp_cipher_ctx_st *)v22;
    v23 = sub_100267ADC();
    sub_100266724(v22, v23, 0, 0, 0);
    sub_10026651C(v5->decryption, 9, 12, 0);
  }
  else
  {
    if ( (unsigned int)objc_msgSend(v15, "isEqualToString:", CFSTR("chacha20-poly1305")) )
    {
      v24 = v5;
      v25 = 2;
    }
    else
    {
      v24 = v5;
      v25 = 0;
    }
    -[DLWCloakObfs setAeadMethod:](v24, "setAeadMethod:", v25);
  }
  v56 = v15;
  v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("browser")));
  v27 = (unsigned int)objc_msgSend(v26, "isEqualToString:", CFSTR("firefox"));
  objc_release(v26);
  if ( v27 )
    -[DLWCloakObfs setUsingFirefox:](v5, "setUsingFirefox:", 1);
  v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("transport")));
  v29 = (unsigned int)objc_msgSend(v28, "isEqualToString:", CFSTR("websocket"));
  objc_release(v28);
  if ( v29 )
  {
    -[DLWCloakObfs setHasRecordLayer:](v5, "setHasRecordLayer:", 0);
    v30 = v5;
    v31 = 0;
  }
  else
  {
    v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("transport")));
    v33 = (unsigned int)objc_msgSend(v32, "isEqualToString:", CFSTR("cdn"));
    objc_release(v32);
    v30 = v5;
    v31 = 1;
    if ( !v33 )
    {
      -[DLWCloakObfs setHasRecordLayer:](v5, "setHasRecordLayer:", 1);
      goto LABEL_20;
    }
  }
  -[DLWCloakObfs setHasTLSLayer:](v30, "setHasTLSLayer:", v31);
LABEL_20:
  v34 = objc_retainAutoreleasedReturnValue(
          +[NSMutableDictionary dictionaryWithCapacity:](
            &OBJC_CLASS___NSMutableDictionary,
            "dictionaryWithCapacity:",
            32));
  -[DLWCloakObfs setSequenceIds:](v5, "setSequenceIds:", v34);
  objc_release(v34);
  arc4random_buf(__buf, 0x20u);
  crypto_scalarmult_base((__int64)&v67, (__int64)__buf);
  crypto_scalarmult((__int64)v66, (__int64)__buf, (__int64)-[NSData bytes](objc_retainAutorelease(v12), "bytes"));
  v35 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v66, 32));
  -[DLWCloakObfs setSharedSecret:](v5, "setSharedSecret:", v35);
  objc_release(v35);
  memset(v60, 0, sizeof(v60));
  v59 = 0u;
  v55 = v12;
  v64 = v67;
  v65 = v68;
  v36 = -[NSData bytes](objc_retainAutorelease(v10), "bytes");
  v37 = -[NSData length](v10, "length");
  if ( v37 >= 0x10 )
    v38 = 16;
  else
    v38 = v37;
  __memcpy_chk(&v59, v36, v38, 48);
  v39 = objc_msgSend(objc_retainAutorelease(v14), "UTF8String");
  v40 = objc_msgSend(v14, "length");
  if ( (unsigned __int64)v40 >= 0xC )
    v41 = 12;
  else
    v41 = (__int64)v40;
  __memcpy_chk(v60, v39, v41, 32);
  BYTE12(v60[0]) = -[DLWCloakObfs aeadMethod](v5, "aeadMethod");
  v42 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
  -[NSDate timeIntervalSince1970](v42, "timeIntervalSince1970");
  v44 = bswap64((unsigned __int64)v43);
  objc_release(v42);
  *(_QWORD *)((char *)v60 + 13) = v44;
  *(_DWORD *)((char *)&v60[1] + 5) = bswap32(arc4random());
  sub_100016F34(&v59, 48, v66, &v64, 12, v61, &v63);
  v45 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v67, 32));
  -[DLWCloakObfs setRandom:](v5, "setRandom:", v45);
  objc_release(v45);
  v46 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v61, 32));
  -[DLWCloakObfs setSessionId:](v5, "setSessionId:", v46);
  objc_release(v46);
  v47 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v62, 32));
  -[DLWCloakObfs setX25519KeyShare:](v5, "setX25519KeyShare:", v47);
  objc_release(v47);
  v48 = (char *)objc_msgSend(v13, "length");
  v49 = (int)v48;
  v50 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", v48 + 5));
  v57 = bswap32(v49 + 3) >> 16;
  -[NSMutableData appendBytes:length:](v50, "appendBytes:length:", &v57, 2);
  -[NSMutableData appendBytes:length:](v50, "appendBytes:length:", &unk_10055F040, 1);
  v57 = bswap32((unsigned int)objc_msgSend(v13, "length")) >> 16;
  -[NSMutableData appendBytes:length:](v50, "appendBytes:length:", &v57, 2);
  -[NSMutableData appendBytes:length:](
    v50,
    "appendBytes:length:",
    objc_msgSend(objc_retainAutorelease(v13), "UTF8String"),
    objc_msgSend(v13, "length"));
  -[DLWCloakObfs setSni:](v5, "setSni:", v50);
  v51 = objc_retainAutoreleasedReturnValue(-[DLWCloakObfs random](v5, "random"));
  v52 = -[NSData mutableCopy](v51, "mutableCopy");
  objc_release(v50);
  objc_release(v51);
  objc_msgSend(v52, "appendBytes:length:", v61, 64);
  v53 = objc_retainAutoreleasedReturnValue(objc_msgSend(v52, "base64EncodedStringWithOptions:", 0));
  -[DLWCloakObfs setFullRaw:](v5, "setFullRaw:", v53);
  objc_release(v53);
  objc_release(v52);
  objc_release(v16);
  objc_release(v56);
  objc_release(v14);
  objc_release(v13);
  objc_release(v55);
  objc_release(v10);
LABEL_27:
  objc_release(v4);
  return v5;
}
