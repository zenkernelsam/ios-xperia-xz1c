// -[DLWServer parseSettings] @ 0x100069270
wa_crypto_settings_s *__cdecl -[DLWServer parseSettings](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  unsigned int v4; // w21
  NSString *v5; // x20
  unsigned __int8 v6; // w21
  __int64 v7; // x20
  NSString *v8; // x20
  NSString *v9; // x20
  NSUInteger v10; // x21
  NSString *v11; // x20
  unsigned int v12; // w21
  NSString *v13; // x21
  unsigned int v14; // w22
  NSCharacterSet *v15; // x20
  NSString *v16; // x21
  NSUInteger v17; // x22
  NSString *v18; // x21
  NSString *v19; // x22
  void *v20; // x21
  NSString *v21; // x22
  NSString *v22; // x0
  NSCharacterSet *v23; // x0
  NSString *v24; // x20
  unsigned int v25; // w21
  NSString *v26; // x21
  unsigned __int8 v27; // w22
  __int64 v28; // x21
  NSString *v29; // x22
  const char *v30; // x23
  NSString *v31; // x24
  NSString *v33; // x20
  unsigned int v34; // w21
  NSString *v35; // x21
  NSString *v36; // x20
  int v37; // w21
  void *v38; // x21
  const char *v39; // x23
  NSString *v40; // x24
  const char *v41; // x25
  id v42; // x26
  NSString *v43; // x20
  char *v44; // x21
  NSString *v45; // x22
  NSString *v46; // x24
  NSString *v47; // x20
  NSString *v48; // x21
  unsigned int v49; // w22
  NSString *v50; // x23
  char *v51; // x21
  __int64 v52; // x1
  __int64 v53; // x22
  NSString *v54; // x23
  NSString *v55; // x24
  NSString *v56; // x23
  NSString *v57; // x21
  void *v58; // x21
  NSString *v59; // x20
  unsigned int v60; // w21
  wa_crypto_settings_s *settings; // x23
  NSBundle *v62; // x21
  unsigned int v63; // w22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v4 = -[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("Vmess"));
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer alterId](self, "alterId"));
    v6 = -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("0"));
    objc_release(v5);
    if ( (v6 & 1) != 0 )
    {
      v7 = 0;
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWServer alterId](self, "alterId"));
      v10 = -[NSString length](v9, "length");
      objc_release(v9);
      if ( v10 )
      {
        v11 = objc_retainAutoreleasedReturnValue(-[DLWServer alterId](self, "alterId"));
        v12 = -[NSString intValue](v11, "intValue");
        objc_release(v11);
        if ( v12 )
          v7 = v12;
        else
          v7 = 0xFFFFFFFFLL;
      }
      else
      {
        v7 = 0xFFFFFFFFLL;
      }
    }
    v26 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
    v27 = -[NSString isEqualToString:](v26, "isEqualToString:", CFSTR("quic"));
    objc_release(v26);
    if ( (v27 & 1) != 0 )
      v28 = 2;
    else
      v28 = -[DLWServer supportsSelfTLS](self, "supportsSelfTLS");
    v29 = objc_retainAutoreleasedReturnValue(-[DLWServer method](self, "method"));
    v30 = -[NSString UTF8String](objc_retainAutorelease(v29), "UTF8String");
    v31 = objc_retainAutoreleasedReturnValue(-[DLWServer password](self, "password"));
    self->_settings = (wa_crypto_settings_s *)sub_1001D1FBC(
                                                v30,
                                                -[NSString UTF8String](objc_retainAutorelease(v31), "UTF8String"),
                                                v7,
                                                v28);
    objc_release(v31);
    v23 = (NSCharacterSet *)v29;
    goto LABEL_24;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString hasPrefix:](v8, "hasPrefix:", CFSTR("HTTP")) )
  {
    objc_release(v8);
    goto LABEL_11;
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v14 = -[NSString isEqualToString:](v13, "isEqualToString:", CFSTR("TrustTunnel"));
  objc_release(v13);
  objc_release(v8);
  if ( v14 )
  {
LABEL_11:
    self->_settings = (wa_crypto_settings_s *)sub_1000EAD20();
    v15 = objc_retainAutoreleasedReturnValue(-[DLWServer user](self, "user"));
    if ( !-[NSCharacterSet length](v15, "length") )
    {
LABEL_16:
      v23 = v15;
LABEL_24:
      objc_release(v23);
      return self->_settings;
    }
    v16 = objc_retainAutoreleasedReturnValue(-[DLWServer password](self, "password"));
    v17 = -[NSString length](v16, "length");
    objc_release(v16);
    objc_release(v15);
    if ( v17 )
    {
      v18 = objc_retainAutoreleasedReturnValue(-[DLWServer user](self, "user"));
      v19 = objc_retainAutoreleasedReturnValue(-[DLWServer password](self, "password"));
      v15 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%@"), v18, v19));
      objc_release(v19);
      objc_release(v18);
      v20 = objc_retainAutoreleasedReturnValue(-[NSCharacterSet dataUsingEncoding:](v15, "dataUsingEncoding:", 4));
      v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "base64EncodedDataWithOptions:", 0));
      objc_release(v20);
      self->_settings->var0 = strndup(
                                (const char *)-[NSString bytes](objc_retainAutorelease(v21), "bytes"),
                                -[NSString length](v21, "length"));
LABEL_14:
      v22 = v21;
LABEL_15:
      objc_release(v22);
      goto LABEL_16;
    }
    return self->_settings;
  }
  v24 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v25 = -[NSString isEqualToString:](v24, "isEqualToString:", CFSTR("Sudoku"));
  objc_release(v24);
  if ( v25 )
  {
    self->_settings = -[DLWServer createSudokuSettings](self, "createSudokuSettings");
  }
  else
  {
    v33 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v34 = -[NSString isEqualToString:](v33, "isEqualToString:", CFSTR("Snell"));
    objc_release(v33);
    if ( v34 )
    {
      v35 = objc_retainAutoreleasedReturnValue(-[DLWServer proto](self, "proto"));
      if ( -[NSString length](v35, "length") )
        v15 = objc_retainAutoreleasedReturnValue(-[DLWServer proto](self, "proto"));
      else
        v15 = (NSCharacterSet *)CFSTR("1");
      objc_release(v35);
      v58 = -[NSCharacterSet UTF8String](objc_retainAutorelease(v15), "UTF8String");
      v21 = objc_retainAutoreleasedReturnValue(-[DLWServer password](self, "password"));
      self->_settings = (wa_crypto_settings_s *)sub_1001579F8(
                                                  v58,
                                                  -[NSString UTF8String](objc_retainAutorelease(v21), "UTF8String"));
      goto LABEL_14;
    }
    v36 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v37 = -[NSString isEqualToString:](v36, "isEqualToString:", CFSTR("Lua"));
    objc_release(v36);
    if ( (v37 & 1) != 0 )
    {
      v15 = objc_retainAutoreleasedReturnValue(-[DLWServer user](self, "user"));
      v38 = -[NSCharacterSet UTF8String](objc_retainAutorelease(v15), "UTF8String");
      v21 = objc_retainAutoreleasedReturnValue(-[DLWServer password](self, "password"));
      v39 = -[NSString UTF8String](objc_retainAutorelease(v21), "UTF8String");
      v40 = objc_retainAutoreleasedReturnValue(-[DLWServer method](self, "method"));
      v41 = -[NSString UTF8String](objc_retainAutorelease(v40), "UTF8String");
      v42 = objc_retainAutoreleasedReturnValue(-[DLWServer luaFile](self, "luaFile"));
      self->_settings = (wa_crypto_settings_s *)sub_1000AF358(
                                                  v38,
                                                  v39,
                                                  v41,
                                                  objc_msgSend(objc_retainAutorelease(v42), "fileSystemRepresentation"));
      objc_release(v42);
      objc_release(v40);
      goto LABEL_14;
    }
    v43 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v44 = -[NSString UTF8String](objc_retainAutorelease(v43), "UTF8String");
    v45 = objc_retainAutoreleasedReturnValue(-[DLWServer method](self, "method"));
    -[NSString UTF8String](objc_retainAutorelease(v45), "UTF8String");
    v46 = objc_retainAutoreleasedReturnValue(-[DLWServer password](self, "password"));
    -[NSString UTF8String](objc_retainAutorelease(v46), "UTF8String");
    self->_settings = (wa_crypto_settings_s *)sub_1000EAD48(v44);
    objc_release(v46);
    objc_release(v45);
    objc_release(v43);
    v47 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v47, "isEqualToString:", CFSTR("Trojan")) )
    {
      v48 = objc_retainAutoreleasedReturnValue(-[DLWServer proto](self, "proto"));
      v49 = -[NSString isEqualToString:](v48, "isEqualToString:", CFSTR("shadowsocks"));
      objc_release(v48);
      objc_release(v47);
      if ( v49 )
      {
        v15 = objc_retainAutoreleasedReturnValue(
                +[NSCharacterSet characterSetWithCharactersInString:](
                  &OBJC_CLASS___NSCharacterSet,
                  "characterSetWithCharactersInString:",
                  CFSTR(":;")));
        v50 = objc_retainAutoreleasedReturnValue(-[DLWServer protoParam](self, "protoParam"));
        v51 = (char *)-[NSString rangeOfCharacterFromSet:](v50, "rangeOfCharacterFromSet:", v15);
        v53 = v52;
        objc_release(v50);
        if ( v51 == (char *)0x7FFFFFFFFFFFFFFFLL )
          goto LABEL_16;
        v54 = objc_retainAutoreleasedReturnValue(-[DLWServer protoParam](self, "protoParam"));
        v55 = objc_retainAutoreleasedReturnValue(-[NSString substringToIndex:](v54, "substringToIndex:", v51));
        objc_release(v54);
        v56 = objc_retainAutoreleasedReturnValue(-[DLWServer protoParam](self, "protoParam"));
        v57 = objc_retainAutoreleasedReturnValue(-[NSString substringFromIndex:](v56, "substringFromIndex:", &v51[v53]));
        objc_release(v56);
        self->_settings->var0 = (void *)sub_10017AC88(
                                          -[NSString UTF8String](objc_retainAutorelease(v55), "UTF8String"),
                                          -[NSString UTF8String](objc_retainAutorelease(v57), "UTF8String"));
        objc_release(v57);
        v22 = v55;
        goto LABEL_15;
      }
    }
    else
    {
      objc_release(v47);
    }
    v59 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v60 = -[NSString isEqualToString:](v59, "isEqualToString:", CFSTR("Shadowsocks"));
    objc_release(v59);
    if ( v60 )
    {
      settings = self->_settings;
      if ( *(&settings->var9 + 5) )
      {
        v15 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
        if ( (objc_opt_respondsToSelector(v15, "isAppStore") & 1) == 0 )
          goto LABEL_16;
        v62 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
        v63 = -[NSBundle isAppStore](v62, "isAppStore");
        objc_release(v62);
        objc_release(v15);
        if ( v63 )
          *(&settings->var9 + 5) = 0;
      }
    }
  }
  return self->_settings;
}
