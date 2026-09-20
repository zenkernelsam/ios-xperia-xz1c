// -[DLWDNSServer parseAddress:] @ 0x100076a60
void __cdecl -[DLWDNSServer parseAddress:](DLWDNSServer *self, SEL a2, id a3)
{
  id v4; // x19
  char *v5; // x21
  void *v6; // x22
  void *v7; // x21
  DLWDNSCryptStamp *v8; // x21
  id v9; // x22
  const char *v10; // x23
  NSURL *v11; // x23
  NSURL *v12; // x23
  NSString *v13; // x24
  NSURL *v14; // x23
  NSNumber *v15; // x24
  NSURL *v16; // x23
  NSNumber *v17; // x24
  NSString *v18; // x24
  void *v19; // x25
  NSURL *v20; // x24
  NSURL *v21; // x0
  NSString *v22; // x22
  NSString *v23; // x22
  NSString *v24; // x22
  NSString *v25; // x23
  unsigned int v26; // w24
  NSString *v27; // x23
  NSString *v28; // x24
  id v29; // x22
  id v30; // x22
  NSString *v31; // x22
  NSUInteger v32; // x23
  NSString *v33; // x22
  int v34; // w23
  DLWDNSServer *v35; // x0
  __int64 v36; // x2
  NSURL *v37; // x0
  NSString *v38; // x22
  NSString *v39; // x22
  id v40; // x22
  NSString *v41; // x22
  int v42; // w23
  DLWDNSServer *v43; // x0
  __int64 v44; // x2
  DLWDNSCryptStamp *v45; // x21
  DLWDNSCryptStamp *v46; // x21
  DLWDNSCryptStamp *v47; // x21
  NSString *v48; // x22
  DLWDNSCryptStamp *v49; // x21
  DLWDNSCryptStamp *v50; // x21
  void *v51; // x22
  void *v52; // x23
  void *v53; // x22
  unsigned int v54; // w23
  void *v55; // x22
  void *v56; // x23
  NSString *v57; // x22
  int v58; // w23
  NSString *v59; // x22
  int v60; // w23
  void *v61; // x21
  char *v62; // x0
  __int64 v63; // x1
  char *v64; // x21
  __int64 v65; // x22
  void *v66; // x23
  void *v67; // x21
  NSString *v68; // x21
  NSString *v69; // x22
  unsigned int v70; // w23
  NSString *v71; // x21
  int v72; // w22
  NSString *v73; // x21
  int v74; // w22
  _BYTE v75[16]; // [xsp+Ch] [xbp-54h] BYREF
  _BYTE v76[4]; // [xsp+1Ch] [xbp-44h] BYREF

  v4 = objc_retain(a3);
  v5 = (char *)objc_msgSend(v4, "rangeOfString:", CFSTR("#"));
  -[DLWDNSServer setAddress:](self, "setAddress:", v4);
  if ( v5 == (char *)0x7FFFFFFFFFFFFFFFLL )
  {
    -[DLWDNSServer setDict:](self, "setDict:", __NSDictionary0__);
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "substringFromIndex:", v5 + 1));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "substringToIndex:", v5));
    objc_release(v4);
    -[DLWDNSServer parseFragment:](self, "parseFragment:", v6);
    objc_release(v6);
    v4 = v7;
  }
  if ( ((unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("https://")) & 1) == 0
    && ((unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("h3://")) & 1) == 0
    && !(unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("h2://")) )
  {
    if ( (unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("tcp://")) )
    {
      -[DLWDNSServer setPort:](self, "setPort:", 53);
      -[DLWDNSServer setType:](self, "setType:", 1);
      v21 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v4));
      v8 = (DLWDNSCryptStamp *)v21;
      if ( !v21 || (v22 = objc_retainAutoreleasedReturnValue(-[NSURL host](v21, "host")), objc_release(v22), !v22) )
      {
LABEL_29:
        v31 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
        v32 = -[NSString length](v31, "length");
        objc_release(v31);
        if ( !v32 )
          goto LABEL_16;
        v33 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
        v34 = inet_pton(2, -[NSString UTF8String](objc_retainAutorelease(v33), "UTF8String"), v76);
        objc_release(v33);
        if ( v34 == 1 )
        {
LABEL_31:
          -[DLWDNSServer setIsIPv4:](self, "setIsIPv4:", 1);
          goto LABEL_16;
        }
        v41 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
        v42 = inet_pton(30, -[NSString UTF8String](objc_retainAutorelease(v41), "UTF8String"), v75);
        objc_release(v41);
        if ( v42 != 1 )
          goto LABEL_16;
        goto LABEL_40;
      }
      v23 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptStamp host](v8, "host"));
      -[DLWDNSServer setHost:](self, "setHost:", v23);
      objc_release(v23);
      v24 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
      if ( -[NSString hasPrefix:](v24, "hasPrefix:", CFSTR("[")) )
      {
        v25 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
        v26 = -[NSString hasSuffix:](v25, "hasSuffix:", CFSTR("]"));
        objc_release(v25);
        objc_release(v24);
        if ( !v26 )
          goto LABEL_27;
        v24 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
        v27 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
        v28 = objc_retainAutoreleasedReturnValue(
                -[NSString substringWithRange:](
                  v24,
                  "substringWithRange:",
                  1,
                  (char *)-[NSString length](v27, "length") - 2));
        -[DLWDNSServer setHost:](self, "setHost:", v28);
        objc_release(v28);
        objc_release(v27);
      }
      objc_release(v24);
LABEL_27:
      v29 = objc_retainAutoreleasedReturnValue((id)-[DLWDNSCryptStamp port](v8, "port"));
      objc_release(v29);
      if ( v29 )
      {
        v30 = objc_retainAutoreleasedReturnValue((id)-[DLWDNSCryptStamp port](v8, "port"));
        -[DLWDNSServer setPort:](self, "setPort:", (unsigned __int16)objc_msgSend(v30, "intValue"));
        objc_release(v30);
      }
      goto LABEL_29;
    }
    if ( ((unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("tls://")) & 1) != 0
      || (unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("dot://")) )
    {
      -[DLWDNSServer setPort:](self, "setPort:", 853);
      v35 = self;
      v36 = 2;
      goto LABEL_35;
    }
    if ( ((unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("quic://")) & 1) != 0
      || (unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("doq://")) )
    {
      -[DLWDNSServer setPort:](self, "setPort:", 853);
      v35 = self;
      v36 = 4;
LABEL_35:
      -[DLWDNSServer setType:](v35, "setType:", v36);
      v37 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v4));
      v8 = (DLWDNSCryptStamp *)v37;
      if ( !v37 )
        goto LABEL_16;
      v38 = objc_retainAutoreleasedReturnValue(-[NSURL host](v37, "host"));
      objc_release(v38);
      if ( !v38 )
        goto LABEL_16;
      v39 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptStamp host](v8, "host"));
      -[DLWDNSServer setHost:](self, "setHost:", v39);
      objc_release(v39);
      v40 = objc_retainAutoreleasedReturnValue((id)-[DLWDNSCryptStamp port](v8, "port"));
      objc_release(v40);
      if ( !v40 )
        goto LABEL_16;
      v9 = objc_retainAutoreleasedReturnValue((id)-[DLWDNSCryptStamp port](v8, "port"));
      -[DLWDNSServer setPort:](self, "setPort:", (unsigned __int16)objc_msgSend(v9, "intValue"));
      goto LABEL_15;
    }
    if ( (unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("sdns://")) )
    {
      v45 = objc_retainAutoreleasedReturnValue(
              +[DLWDNSCryptStamp stampWithString:error:](
                &OBJC_CLASS___DLWDNSCryptStamp,
                "stampWithString:error:",
                v4,
                0));
      -[DLWDNSServer setDnsCryptStamp:](self, "setDnsCryptStamp:", v45);
      objc_release(v45);
      v46 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dnsCryptStamp](self, "dnsCryptStamp"));
      objc_release(v46);
      if ( !v46 )
        goto LABEL_17;
      -[DLWDNSServer setType:](self, "setType:", 5);
      v47 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dnsCryptStamp](self, "dnsCryptStamp"));
      v48 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptStamp host](v47, "host"));
      -[DLWDNSServer setHost:](self, "setHost:", v48);
      objc_release(v48);
      objc_release(v47);
      v49 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dnsCryptStamp](self, "dnsCryptStamp"));
      -[DLWDNSServer setPort:](self, "setPort:", -[DLWDNSCryptStamp port](v49, "port"));
      objc_release(v49);
      v50 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dnsCryptStamp](self, "dnsCryptStamp"));
      -[DLWDNSServer setIsIPv4:](self, "setIsIPv4:", -[DLWDNSCryptStamp isIPv4](v50, "isIPv4"));
      objc_release(v50);
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dnsCryptStamp](self, "dnsCryptStamp"));
      v44 = -[DLWDNSCryptStamp isIPv6](v8, "isIPv6");
      v43 = self;
      goto LABEL_41;
    }
    if ( (unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("[")) )
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "componentsSeparatedByString:", CFSTR("]")));
      v51 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptStamp objectAtIndexedSubscript:](v8, "objectAtIndexedSubscript:", 0));
      v52 = objc_retainAutoreleasedReturnValue(objc_msgSend(v51, "substringFromIndex:", 1));
      -[DLWDNSServer setHost:](self, "setHost:", v52);
      objc_release(v52);
      objc_release(v51);
      -[DLWDNSServer setPort:](self, "setPort:", 53);
      -[DLWDNSServer setType:](self, "setType:", 0);
      if ( -[DLWDNSCryptStamp count](v8, "count") == (void *)2 )
      {
        v53 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptStamp objectAtIndexedSubscript:](v8, "objectAtIndexedSubscript:", 1));
        v54 = (unsigned int)objc_msgSend(v53, "hasPrefix:", CFSTR(":"));
        objc_release(v53);
        if ( v54 )
        {
          v55 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptStamp objectAtIndexedSubscript:](v8, "objectAtIndexedSubscript:", 1));
          v56 = objc_retainAutoreleasedReturnValue(objc_msgSend(v55, "substringFromIndex:", 1));
          -[DLWDNSServer setPort:](self, "setPort:", (unsigned __int16)objc_msgSend(v56, "intValue"));
          objc_release(v56);
          objc_release(v55);
        }
      }
      v57 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
      v58 = inet_pton(2, -[NSString UTF8String](objc_retainAutorelease(v57), "UTF8String"), v76);
      objc_release(v57);
      if ( v58 == 1 )
        goto LABEL_31;
      v59 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
      v60 = inet_pton(30, -[NSString UTF8String](objc_retainAutorelease(v59), "UTF8String"), v75);
      objc_release(v59);
      if ( !v60 )
        goto LABEL_16;
LABEL_40:
      v43 = self;
      v44 = 1;
LABEL_41:
      -[DLWDNSServer setIsIPv6:](v43, "setIsIPv6:", v44);
      goto LABEL_16;
    }
    -[DLWDNSServer setPort:](self, "setPort:", 53);
    -[DLWDNSServer setType:](self, "setType:", 0);
    if ( (unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("udp://")) )
    {
      v61 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "substringFromIndex:", 6));
      objc_release(v4);
      v4 = v61;
    }
    v62 = (char *)objc_msgSend(v4, "rangeOfString:options:", CFSTR(":"), 4);
    if ( v62 == (char *)0x7FFFFFFFFFFFFFFFLL )
    {
      -[DLWDNSServer setHost:](self, "setHost:", v4);
    }
    else
    {
      v64 = v62;
      v65 = v63;
      if ( inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(v4), "UTF8String"), v75) )
      {
        -[DLWDNSServer setHost:](self, "setHost:", v4);
        goto LABEL_61;
      }
      v66 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "substringToIndex:", v64));
      -[DLWDNSServer setHost:](self, "setHost:", v66);
      objc_release(v66);
      v67 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "substringFromIndex:", &v64[v65]));
      -[DLWDNSServer setPort:](self, "setPort:", (unsigned __int16)objc_msgSend(v67, "intValue"));
      objc_release(v67);
    }
    v68 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
    if ( -[NSString isEqualToString:](v68, "isEqualToString:", CFSTR("syslib")) )
    {
      objc_release(v68);
LABEL_66:
      -[DLWDNSServer setHost:](self, "setHost:", CFSTR("224.0.0.251"));
      -[DLWDNSServer setIsIPv4:](self, "setIsIPv4:", 1);
      -[DLWDNSServer setPort:](self, "setPort:", 5353);
      goto LABEL_17;
    }
    v69 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
    v70 = -[NSString isEqualToString:](v69, "isEqualToString:", CFSTR("mdns"));
    objc_release(v69);
    objc_release(v68);
    if ( v70 )
      goto LABEL_66;
    v71 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
    v72 = inet_pton(2, -[NSString UTF8String](objc_retainAutorelease(v71), "UTF8String"), v76);
    objc_release(v71);
    if ( v72 == 1 )
    {
      -[DLWDNSServer setIsIPv4:](self, "setIsIPv4:", 1);
      goto LABEL_17;
    }
    v73 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](self, "host"));
    v74 = inet_pton(30, -[NSString UTF8String](objc_retainAutorelease(v73), "UTF8String"), v75);
    objc_release(v73);
    if ( v74 != 1 )
      goto LABEL_17;
LABEL_61:
    -[DLWDNSServer setIsIPv6:](self, "setIsIPv6:", 1);
    goto LABEL_17;
  }
  -[DLWDNSServer setPort:](self, "setPort:", 443);
  -[DLWDNSServer setType:](self, "setType:", 3);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "componentsSeparatedByString:", CFSTR("/")));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptStamp objectAtIndexedSubscript:](v8, "objectAtIndexedSubscript:", 2));
  v10 = (const char *)objc_msgSend(objc_retainAutorelease(v9), "UTF8String");
  if ( (unsigned int)objc_msgSend(v9, "hasPrefix:", CFSTR("["))
    && (unsigned int)objc_msgSend(v9, "hasPrefix:", CFSTR("]")) )
  {
    -[DLWDNSServer setIsIPv6:](self, "setIsIPv6:", 1);
LABEL_12:
    v11 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v4));
    -[DLWDNSServer setURL:](self, "setURL:", v11);
    goto LABEL_13;
  }
  if ( inet_pton(2, v10, v76) )
  {
    -[DLWDNSServer setIsIPv4:](self, "setIsIPv4:", 1);
    goto LABEL_12;
  }
  if ( !inet_pton(30, v10, v75) )
    goto LABEL_12;
  -[DLWDNSServer setIsIPv6:](self, "setIsIPv6:", 1);
  v11 = (NSURL *)-[DLWDNSCryptStamp mutableCopy](v8, "mutableCopy");
  v18 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]"), v9));
  -[NSURL setObject:atIndexedSubscript:](v11, "setObject:atIndexedSubscript:", v18, 2);
  objc_release(v18);
  v19 = objc_retainAutoreleasedReturnValue(-[NSURL componentsJoinedByString:](v11, "componentsJoinedByString:", CFSTR("/")));
  v20 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v19));
  -[DLWDNSServer setURL:](self, "setURL:", v20);
  objc_release(v20);
  objc_release(v19);
LABEL_13:
  objc_release(v11);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer URL](self, "URL"));
  v13 = objc_retainAutoreleasedReturnValue(-[NSURL host](v12, "host"));
  -[DLWDNSServer setHost:](self, "setHost:", v13);
  objc_release(v13);
  objc_release(v12);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer URL](self, "URL"));
  v15 = objc_retainAutoreleasedReturnValue(-[NSURL port](v14, "port"));
  objc_release(v15);
  objc_release(v14);
  if ( v15 )
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer URL](self, "URL"));
    v17 = objc_retainAutoreleasedReturnValue(-[NSURL port](v16, "port"));
    -[DLWDNSServer setPort:](self, "setPort:", (unsigned __int16)-[NSNumber intValue](v17, "intValue"));
    objc_release(v17);
    objc_release(v16);
  }
LABEL_15:
  objc_release(v9);
LABEL_16:
  objc_release(v8);
LABEL_17:
  objc_release(v4);
}
