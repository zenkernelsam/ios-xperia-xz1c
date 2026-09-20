// -[DLWAmneziaWGObfuscator initWithString:] @ 0x100152034
DLWAmneziaWGObfuscator *__cdecl -[DLWAmneziaWGObfuscator initWithString:](DLWAmneziaWGObfuscator *self, SEL a2, id a3)
{
  DLWAmneziaWGSettings *v4; // x21
  NSDictionary *v5; // x28
  id v6; // x21
  id v7; // x21
  id v8; // x21
  __int64 v9; // x1
  int junkPacketMinSize; // w8
  DLWAmneziaWGJunkManager *v11; // x0
  DLWAmneziaWGJunkManager *generators; // x8
  unsigned int *v13; // x28
  __int64 v14; // x20
  __int64 v15; // x27
  __int64 v16; // x19
  NSString *v17; // x23
  id v18; // x22
  _WORD *v19; // x26
  __int64 v20; // x25
  unsigned int v21; // t1
  unsigned int v22; // w9
  DLWLogger *v23; // x22
  id v24; // x25
  __int64 v25; // x0
  id v26; // x0
  void *v27; // x26
  NSString *v28; // x21
  unsigned __int8 *headerProtectionKey; // x19
  NSString *v30; // x27
  NSCharacterSet *v31; // x24
  NSString *v32; // x22
  __int64 v33; // x24
  unsigned int v34; // w0
  int v35; // w10
  int v36; // w9
  unsigned int v37; // w20
  unsigned int v38; // w0
  unsigned int v39; // w8
  int v40; // w10
  unsigned int v41; // w9
  DLWAmneziaWGObfuscator *v42; // x25
  DLWLogger *v43; // x19
  void *v44; // x24
  _OWORD *v45; // x0
  __int128 v46; // q0
  int8x16_t v47; // q0
  __int64 v48; // x19
  DLWLogger *v49; // x23
  __int64 v50; // x19
  id v51; // x24
  DLWLogger *v52; // x25
  unsigned __int64 v53; // x8
  unsigned int *p_max; // x9
  __int64 v55; // x10
  wireguard_type_range_s *v56; // x11
  __int64 v57; // x13
  unsigned int *v58; // x15
  unsigned int *v59; // x14
  unsigned int v60; // t1
  char *v61; // x20
  char *v62; // x19
  NSString *v63; // x25
  id v64; // x0
  void *v65; // x26
  id v66; // x28
  id v67; // x0
  DLWLogger *v68; // x0
  const __CFString *v69; // x3
  DLWLogger *v70; // x24
  DLWLogger *v71; // x26
  DLWLogger *v72; // x0
  DLWLogger *v73; // x0
  const __CFString *v74; // x3
  DLWLogger *v76; // x27
  void *v77; // x20
  DLWLogger *v78; // x19
  void *v79; // x27
  id v80; // [xsp+0h] [xbp-100h]
  __int64 v81; // [xsp+8h] [xbp-F8h]
  wireguard_type_range_s *magicHeaders; // [xsp+18h] [xbp-E8h]
  unsigned __int16 *msgTypeToJunkSize; // [xsp+20h] [xbp-E0h]
  NSDictionary *v84; // [xsp+28h] [xbp-D8h]
  DLWAmneziaWGObfuscator *v85; // [xsp+30h] [xbp-D0h]
  id v86; // [xsp+38h] [xbp-C8h] BYREF
  objc_super v87; // [xsp+40h] [xbp-C0h] BYREF
  _QWORD v88[10]; // [xsp+50h] [xbp-B0h] BYREF

  v4 = objc_retainAutoreleasedReturnValue(+[DLWAmneziaWGSettings settingsWithString:](&OBJC_CLASS___DLWAmneziaWGSettings, "settingsWithString:", a3));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWAmneziaWGSettings values](v4, "values"));
  objc_release(v4);
  if ( !-[NSDictionary count](v5, "count") )
  {
    v42 = 0;
    goto LABEL_106;
  }
  v87.receiver = self;
  v87.super_class = (Class)&OBJC_CLASS___DLWAmneziaWGObfuscator;
  self = -[DLWAmneziaWGObfuscator init](&v87, "init");
  self->udpWindow = 500;
  v6 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("jc")));
  self->junkPacketCount = (unsigned __int16)objc_msgSend(v6, "unsignedIntValue");
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("jmin")));
  self->junkPacketMinSize = (unsigned __int16)objc_msgSend(v7, "unsignedIntValue");
  objc_release(v7);
  v84 = v5;
  v8 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("jmax")));
  self->junkPacketMaxSize = (unsigned __int16)objc_msgSend(v8, "unsignedIntValue");
  objc_release(v8);
  if ( self->junkPacketCount )
  {
    junkPacketMinSize = self->junkPacketMinSize;
    if ( junkPacketMinSize == self->junkPacketMaxSize )
      self->junkPacketMaxSize = junkPacketMinSize + 1;
  }
  v11 = (DLWAmneziaWGJunkManager *)objc_opt_new(&OBJC_CLASS___DLWAmneziaWGJunkManager, v9);
  generators = self->generators;
  self->generators = v11;
  objc_release(generators);
  -[DLWAmneziaWGJunkManager setDefaultJunkCount:](self->generators, "setDefaultJunkCount:", self->junkPacketCount);
  magicHeaders = self->magicHeaders;
  msgTypeToJunkSize = self->msgTypeToJunkSize;
  v13 = (unsigned int *)&unk_10055FAA8;
  v14 = 1;
  v15 = 24;
  v16 = 64;
  v85 = self;
  do
  {
    v17 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("s%d"), v14));
    v18 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v84, "objectForKeyedSubscript:"));
    v19 = (_WORD *)((char *)self + v16);
    *(v19 - 4) = (unsigned __int16)objc_msgSend(v18, "unsignedIntValue");
    objc_release(v18);
    v21 = *v13++;
    v20 = v21;
    v22 = (unsigned __int16)(*(v19 - 4) + v21);
    *v19 = *(v19 - 4) + v21;
    if ( v22 >= 0x6A4 )
    {
      if ( byte_100804E10 == 1 )
      {
        v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v23,
          "log:format:",
          0,
          CFSTR("wireguard amneziawg init header size(%d) + junk size => %d should be smaller than max segment size: %d"),
          v20,
          (unsigned __int16)*(v19 - 4),
          1700);
        v42 = 0;
        v5 = v84;
        self = v85;
        v28 = v17;
        goto LABEL_104;
      }
      v42 = 0;
      v5 = v84;
      self = v85;
      v28 = v17;
      goto LABEL_105;
    }
    v23 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("h%d"), v14));
    v24 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v84, "objectForKeyedSubscript:", v23));
    v25 = objc_opt_class(&OBJC_CLASS___NSString);
    if ( (objc_opt_isKindOfClass(v24, v25) & 1) != 0 )
      v26 = objc_retain(v24);
    else
      v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v24, "description"));
    v27 = v26;
    v28 = v17;
    if ( v26 && objc_msgSend(v26, "length") )
    {
      if ( (sub_100152C04(v27, (char *)v85 + v15) & 1) == 0 )
      {
        if ( byte_100804E10 == 1 )
        {
          v43 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](
            v43,
            "log:format:",
            0,
            CFSTR("wireguard amneziawg %@ invalid header range => %@"),
            v23,
            v27);
          objc_release(v43);
        }
        objc_release(v27);
        objc_release(v24);
        v42 = 0;
        v5 = v84;
        self = v85;
        goto LABEL_104;
      }
    }
    else
    {
      *(int32x2_t *)((char *)&v85->super.isa + v15) = vdup_n_s32(v14);
    }
    objc_release(v27);
    objc_release(v24);
    objc_release(v23);
    objc_release(v17);
    v15 += 8;
    v16 += 2;
    v14 = (unsigned int)(v14 + 1);
    self = v85;
  }
  while ( v15 != 56 );
  v85->v3Config.transport_padding = v85->msgTypeToJunkSize[3];
  v5 = v84;
  v28 = (NSString *)objc_retainAutoreleasedReturnValue(
                      -[NSDictionary objectForKeyedSubscript:](
                        v84,
                        "objectForKeyedSubscript:",
                        CFSTR("header_protection_key")));
  if ( -[NSString length](v28, "length") )
  {
    v85->hasV3Config = 1;
    headerProtectionKey = v85->headerProtectionKey;
    v30 = objc_retain(v28);
    v31 = objc_retainAutoreleasedReturnValue(
            +[NSCharacterSet whitespaceAndNewlineCharacterSet](
              &OBJC_CLASS___NSCharacterSet,
              "whitespaceAndNewlineCharacterSet"));
    v32 = objc_retainAutoreleasedReturnValue(-[NSString stringByTrimmingCharactersInSet:](v30, "stringByTrimmingCharactersInSet:", v31));
    objc_release(v31);
    if ( (void *)-[NSString length](v32, "length") == (void *)64 )
    {
      v33 = 0;
      while ( 1 )
      {
        v34 = -[NSString characterAtIndex:](v32, "characterAtIndex:", v33);
        if ( v34 - 65 >= 6 )
          v35 = -1;
        else
          v35 = v34 - 55;
        if ( v34 - 97 <= 5 )
          v36 = v34 - 87;
        else
          v36 = v35;
        if ( v34 - 48 <= 9 )
          v37 = v34 - 48;
        else
          v37 = v36;
        v38 = -[NSString characterAtIndex:](v32, "characterAtIndex:", v33 + 1);
        v39 = v38 - 48;
        if ( v38 - 65 >= 6 )
          v40 = -1;
        else
          v40 = v38 - 55;
        if ( v38 - 97 <= 5 )
          v41 = v38 - 87;
        else
          v41 = v40;
        if ( v39 > 9 )
          v39 = v41;
        if ( (v37 & 0x80000000) != 0 || (v39 & 0x80000000) != 0 )
          break;
        *headerProtectionKey++ = v39 | (16 * v37);
        v33 += 2;
        if ( v33 == 64 )
          goto LABEL_49;
      }
LABEL_83:
      objc_release(v32);
      objc_release(v30);
      if ( byte_100804E10 == 1 )
      {
        v68 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v23 = v68;
        v69 = CFSTR("wireguard amneziawg invalid header protection key");
LABEL_94:
        -[DLWLogger log:format:](v68, "log:format:", 0, v69, v80, v81);
        v42 = 0;
        v28 = v30;
        goto LABEL_104;
      }
      goto LABEL_95;
    }
    v44 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSData), "initWithBase64EncodedString:options:", v32, 0);
    if ( objc_msgSend(v44, "length") != (void *)32 )
    {
      objc_release(v44);
      goto LABEL_83;
    }
    v45 = objc_msgSend(objc_retainAutorelease(v44), "bytes");
    v46 = v45[1];
    *(_OWORD *)headerProtectionKey = *v45;
    *(_OWORD *)&v85->headerProtectionKey[16] = v46;
    objc_release(v44);
LABEL_49:
    objc_release(v32);
    objc_release(v30);
    v47 = vorrq_s8(*(int8x16_t *)&v85->headerProtectionKey[16], *(int8x16_t *)v85->headerProtectionKey);
    if ( vorr_s8(*(int8x8_t *)v47.i8, (int8x8_t)*(_OWORD *)&vextq_s8(v47, v47, 8u)) )
    {
      v48 = 0;
      while ( msgTypeToJunkSize[v48] > 0xBu )
      {
        if ( ++v48 == 4 )
        {
          v85->headerProtectionEnabled = 1;
          goto LABEL_54;
        }
      }
      if ( byte_100804E10 == 1 )
      {
        v68 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v23 = v68;
        v80 = (id)(v48 + 1);
        v81 = 12;
        v69 = CFSTR("wireguard amneziawg s%d must be at least %d to use header protection");
        goto LABEL_94;
      }
LABEL_95:
      v42 = 0;
      v28 = v30;
      goto LABEL_105;
    }
  }
LABEL_54:
  v23 = (DLWLogger *)objc_retainAutoreleasedReturnValue(
                       -[NSDictionary objectForKeyedSubscript:](
                         v84,
                         "objectForKeyedSubscript:",
                         CFSTR("content_padding_addition")));
  if ( -[DLWLogger length](v23, "length") )
  {
    v85->hasV3Config = 1;
    if ( (sub_100152C04(v23, &v85->v3Config) & 1) == 0 )
    {
      if ( byte_100804E10 != 1 )
      {
        v42 = 0;
        goto LABEL_104;
      }
      v49 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v49,
        "log:format:",
        0,
        CFSTR("wireguard amneziawg invalid content padding addition => %@"),
        v23);
LABEL_87:
      v42 = 0;
      goto LABEL_103;
    }
  }
  v49 = (DLWLogger *)objc_retainAutoreleasedReturnValue(
                       -[NSDictionary objectForKeyedSubscript:](
                         v84,
                         "objectForKeyedSubscript:",
                         CFSTR("random_trailers")));
  if ( -[DLWLogger length](v49, "length") )
  {
    v85->hasV3Config = 1;
    if ( (sub_100152CF4(v49, &v85->v3Config.random_trailers) & 1) == 0 )
    {
      if ( byte_100804E10 == 1 )
      {
        v70 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v70, "log:format:", 0, CFSTR("wireguard amneziawg invalid random trailers => %@"), v49);
        objc_release(v70);
      }
      goto LABEL_87;
    }
  }
  v50 = 0;
  v88[0] = CFSTR("rekey_after_time");
  v88[1] = &v85->v3Config.rekey_after_time;
  v88[2] = CFSTR("rekey_timeout");
  v88[3] = &v85->v3Config.rekey_timeout;
  v88[4] = CFSTR("reject_after_time");
  v88[5] = &v85->v3Config.reject_after_time;
  v88[6] = CFSTR("keepalive_timeout");
  v88[7] = &v85->v3Config.keepalive_timeout;
  v88[8] = CFSTR("max_handshake_attempts");
  v88[9] = &v85->v3Config.max_handshake_attempts;
  do
  {
    v51 = objc_retain((id)v88[v50]);
    v52 = (DLWLogger *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v84, "objectForKeyedSubscript:", v51));
    if ( -[DLWLogger length](v52, "length") )
    {
      v85->hasV3Config = 1;
      if ( (sub_100152C04(v52, v88[v50 + 1]) & 1) == 0 )
      {
        if ( byte_100804E10 == 1 )
        {
          v71 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v71, "log:format:", 0, CFSTR("wireguard amneziawg invalid %@ => %@"), v51, v52);
          v72 = v71;
          self = v85;
          objc_release(v72);
        }
        goto LABEL_100;
      }
    }
    objc_release(v52);
    objc_release(v51);
    v50 += 2;
  }
  while ( v50 != 10 );
  v51 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v84, "objectForKeyedSubscript:", CFSTR("disable_cookies")));
  if ( objc_msgSend(v51, "length") )
  {
    v85->hasV3Config = 1;
    if ( (sub_100152CF4(v51, &v85->v3Config.disable_cookies) & 1) == 0 )
    {
      if ( byte_100804E10 == 1 )
      {
        v73 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v52 = v73;
        v80 = v51;
        v74 = CFSTR("wireguard amneziawg invalid disable cookies => %@");
        goto LABEL_99;
      }
LABEL_101:
      v42 = 0;
      goto LABEL_102;
    }
  }
  v53 = 0;
  p_max = &v85->magicHeaders[1].max;
  v55 = 3;
  do
  {
    if ( v53 <= 2 )
    {
      v56 = &magicHeaders[v53];
      v57 = v55;
      v58 = p_max;
      v59 = p_max;
      while ( 1 )
      {
        v60 = *v59;
        v59 += 2;
        if ( v56->min <= v60 && v56->max >= *(v58 - 1) )
          break;
        v58 = v59;
        if ( !--v57 )
          goto LABEL_70;
      }
      if ( byte_100804E10 == 1 )
      {
        v73 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v52 = v73;
        v74 = CFSTR("wireguard amneziawg headers must not overlap");
LABEL_99:
        -[DLWLogger log:format:](v73, "log:format:", 0, v74, v80);
LABEL_100:
        objc_release(v52);
        goto LABEL_101;
      }
      goto LABEL_101;
    }
LABEL_70:
    ++v53;
    p_max += 2;
    --v55;
  }
  while ( v53 != 4 );
  v61 = 0;
  while ( 1 )
  {
    v62 = v61 + 1;
    v63 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("i%d"), v61 + 1));
    v64 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v63));
    if ( !v64 )
      goto LABEL_78;
    v65 = v64;
    if ( v61 != (char *)-[DLWAmneziaWGJunkManager count](v85->generators, "count") )
      break;
    v86 = 0;
    v66 = objc_retainAutoreleasedReturnValue(
            +[DLWAmneziaWGJunkManager parsePacketGeneratorWithName:input:error:](
              &OBJC_CLASS___DLWAmneziaWGJunkManager,
              "parsePacketGeneratorWithName:input:error:",
              v63,
              v65,
              &v86));
    v67 = objc_retain(v86);
    if ( v67 )
    {
      v77 = v67;
      if ( byte_100804E10 == 1 )
      {
        v78 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v79 = objc_retainAutoreleasedReturnValue(objc_msgSend(v77, "localizedDescription"));
        -[DLWLogger log:format:](v78, "log:format:", 0, CFSTR("wireguard amneziawg %@ error %@"), v63, v79);
        objc_release(v79);
        objc_release(v78);
      }
      -[DLWAmneziaWGJunkManager removeAllGenerators](v85->generators, "removeAllGenerators");
      objc_release(v66);
      objc_release(v77);
      v5 = v84;
      goto LABEL_113;
    }
    if ( v66 )
      -[DLWAmneziaWGJunkManager appendGenerator:](v85->generators, "appendGenerator:", v66);
    objc_release(v66);
    objc_release(v65);
    v5 = v84;
LABEL_78:
    objc_release(v63);
    ++v61;
    if ( v62 == (char *)5 )
      goto LABEL_114;
  }
  if ( byte_100804E10 == 1 )
  {
    v76 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v76,
      "log:format:",
      0,
      CFSTR("wireguard amneziawg %@ error junk packet index should be consecutive"),
      v63);
    objc_release(v76);
  }
  -[DLWAmneziaWGJunkManager removeAllGenerators](v85->generators, "removeAllGenerators");
LABEL_113:
  objc_release(v65);
  objc_release(v63);
LABEL_114:
  self = v85;
  v42 = objc_retain(v85);
LABEL_102:
  objc_release(v51);
LABEL_103:
  objc_release(v49);
LABEL_104:
  objc_release(v23);
LABEL_105:
  objc_release(v28);
LABEL_106:
  objc_release(v5);
  objc_release(self);
  return v42;
}
