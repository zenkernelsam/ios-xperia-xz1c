// -[DLWServer upgrade] @ 0x10005efc0
void __cdecl -[DLWServer upgrade](DLWServer *self, SEL a2)
{
  NSString *v3; // x0
  NSString *uuid; // x8
  NSString *v5; // x0
  NSString *chain; // x8
  NSString *v7; // x20
  NSUInteger v8; // x21
  NSString *v9; // x21
  id v10; // x20
  DLWServer *forward; // x0
  NSString *reserved; // x0
  NSString *v13; // x20
  unsigned __int8 v14; // w21
  NSString *v15; // x20
  NSString *v16; // x21
  unsigned int v17; // w22
  NSString *v18; // x20
  NSString *v19; // x21
  NSString *v20; // x22
  NSString *v21; // x23
  NSString *v22; // x20
  unsigned int v23; // w21
  NSString *v24; // x20
  unsigned int v25; // w21
  NSString *v26; // x0
  NSString *v27; // x20
  unsigned int v28; // w21
  const __CFString *v29; // x2
  unsigned int v30; // w21
  NSNumber *v31; // x20
  NSString *v32; // x21
  unsigned __int8 v33; // w22
  NSDictionary *v34; // x20
  NSUInteger v35; // x21
  NSString *v36; // x20
  unsigned int v37; // w21
  NSDictionary *v38; // x21
  NSString *v39; // x20
  unsigned int v40; // w21
  NSArray *randomHosts; // x20
  NSString *v42; // x21
  unsigned __int8 v43; // w22
  DLWServerObfsParameters *v44; // x0
  DLWServerObfsParameters *obfsParameters; // x8
  NSString *v46; // x21
  NSString *v47; // x24
  unsigned __int8 v48; // w25
  NSString *v49; // x22
  unsigned int v50; // w23
  NSArray *v51; // x0
  const __CFString *v52; // [xsp+0h] [xbp-80h] BYREF
  _QWORD v53[3]; // [xsp+8h] [xbp-78h] BYREF
  _QWORD v54[3]; // [xsp+20h] [xbp-60h] BYREF

  if ( -[NSString length](self->_uuid, "length") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[NSString uppercaseString](self->_uuid, "uppercaseString"));
    uuid = self->_uuid;
    self->_uuid = v3;
    objc_release(uuid);
  }
  if ( -[NSString length](self->_chain, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[NSString uppercaseString](self->_chain, "uppercaseString"));
    chain = self->_chain;
    self->_chain = v5;
    objc_release(chain);
  }
  if ( -[DLWServer supportsCert](self, "supportsCert")
    && (v7 = objc_retainAutoreleasedReturnValue(-[DLWServer cert](self, "cert")),
        v8 = -[NSString length](v7, "length"),
        objc_release(v7),
        v8) )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWServer cert](self, "cert"));
    v10 = objc_retainAutoreleasedReturnValue(+[DLWCert parseFromString:](&OBJC_CLASS___DLWCert, "parseFromString:", v9));
    -[DLWServer setCert:](self, "setCert:", v10);
    objc_release(v10);
    objc_release(v9);
  }
  else
  {
    -[DLWServer setCert:](self, "setCert:", &stru_100735290);
  }
  forward = self->_forward;
  self->_forward = 0;
  objc_release(forward);
  if ( -[NSString isEqualToString:](self->_obfs, "isEqualToString:", CFSTR("xhttp"))
    && !-[NSString length](self->_mode, "length")
    && (-[NSString isEqualToString:](self->_reserved, "isEqualToString:", CFSTR("stream-one"))
     || -[NSString isEqualToString:](self->_reserved, "isEqualToString:", CFSTR("stream-up"))
     || -[NSString isEqualToString:](self->_reserved, "isEqualToString:", CFSTR("packet-up"))) )
  {
    objc_storeStrong((id *)&self->_mode, self->_reserved);
    reserved = self->_reserved;
    self->_reserved = (NSString *)&stru_100735290;
    objc_release(reserved);
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v14 = -[NSString isEqualToString:](v13, "isEqualToString:", CFSTR("Subscribe"));
  objc_release(v13);
  if ( (v14 & 1) != 0 )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWServer data](self, "data"));
    if ( -[NSString length](v15, "length") )
    {
      v16 = objc_retainAutoreleasedReturnValue(-[DLWServer data](self, "data"));
      v17 = -[NSString isSubscribeChildURL](v16, "isSubscribeChildURL");
      objc_release(v16);
      objc_release(v15);
      if ( v17 )
        -[DLWServer setData:](self, "setData:", &stru_100735290);
    }
    else
    {
      objc_release(v15);
    }
  }
  else
  {
    -[DLWServer parsePort](self, "parsePort");
  }
  if ( -[DLWServer mux](self, "mux") )
  {
    v18 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v18, "isEqualToString:", CFSTR("Vmess")) )
    {
LABEL_29:
      objc_release(v18);
      goto LABEL_30;
    }
    v19 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v19, "isEqualToString:", CFSTR("VLESS")) )
    {
LABEL_28:
      objc_release(v19);
      goto LABEL_29;
    }
    v20 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v20, "isEqualToString:", CFSTR("Trojan")) )
    {
LABEL_27:
      objc_release(v20);
      goto LABEL_28;
    }
    v21 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( -[NSString isEqualToString:](v21, "isEqualToString:", CFSTR("Sudoku")) )
    {
      objc_release(v21);
      goto LABEL_27;
    }
    v47 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v48 = -[NSString isEqualToString:](v47, "isEqualToString:", CFSTR("Snell"));
    objc_release(v47);
    objc_release(v21);
    objc_release(v20);
    objc_release(v19);
    objc_release(v18);
    if ( (v48 & 1) == 0 )
      -[DLWServer setMux:](self, "setMux:", 0);
  }
LABEL_30:
  v22 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v23 = -[NSString isEqualToString:](v22, "isEqualToString:", CFSTR("Masque"));
  objc_release(v22);
  if ( v23 )
  {
    -[DLWServer setType:](self, "setType:", CFSTR("MASQUE"));
    goto LABEL_38;
  }
  v24 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v25 = -[NSString isEqualToString:](v24, "isEqualToString:", CFSTR("Brook"));
  objc_release(v24);
  v26 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  v27 = v26;
  if ( v25 )
  {
    v28 = -[NSString isEqualToString:](v26, "isEqualToString:", CFSTR("websocket"));
    objc_release(v27);
    if ( !v28 )
      goto LABEL_38;
    v29 = CFSTR("ws");
  }
  else
  {
    v30 = -[NSString isEqualToString:](v26, "isEqualToString:", CFSTR("ws"));
    objc_release(v27);
    if ( !v30 )
      goto LABEL_38;
    v29 = CFSTR("websocket");
  }
  -[DLWServer setObfs:](self, "setObfs:", v29);
LABEL_38:
  v31 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  if ( !-[NSNumber length](v31, "length") )
  {
LABEL_45:
    objc_release(v31);
    goto LABEL_47;
  }
  v32 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  v33 = -[NSString isEqualToString:](v32, "isEqualToString:", CFSTR("none"));
  objc_release(v32);
  objc_release(v31);
  if ( (v33 & 1) == 0 )
  {
    if ( !-[DLWServer canAddPlugin](self, "canAddPlugin") )
    {
      -[DLWServer setPlugin:](self, "setPlugin:", CFSTR("none"));
      goto LABEL_47;
    }
    if ( -[DLWServer supportsPlugin](self, "supportsPlugin") )
    {
      v34 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
      v35 = -[NSDictionary count](v34, "count");
      objc_release(v34);
      if ( !v35 )
      {
        v36 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
        v37 = -[NSString isEqualToString:](v36, "isEqualToString:", CFSTR("v2ray-plugin"));
        objc_release(v36);
        if ( !v37 )
        {
          -[DLWServer setPluginParam:](self, "setPluginParam:", __NSDictionary0__);
          goto LABEL_47;
        }
        v53[0] = CFSTR("tls");
        v31 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
        v54[0] = v31;
        v54[1] = CFSTR("cloudfront.com");
        v53[1] = CFSTR("host");
        v53[2] = CFSTR("mode");
        v54[2] = CFSTR("websocket");
        v38 = objc_retainAutoreleasedReturnValue(
                +[NSDictionary dictionaryWithObjects:forKeys:count:](
                  &OBJC_CLASS___NSDictionary,
                  "dictionaryWithObjects:forKeys:count:",
                  v54,
                  v53,
                  3));
        -[DLWServer setPluginParam:](self, "setPluginParam:", v38);
        objc_release(v38);
        goto LABEL_45;
      }
    }
  }
LABEL_47:
  if ( -[DLWServer mux](self, "mux") )
  {
    v39 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
    v40 = -[NSString isEqualToString:](v39, "isEqualToString:", CFSTR("grpc"));
    objc_release(v39);
    if ( v40 )
      -[DLWServer setMux:](self, "setMux:", 0);
  }
  randomHosts = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( ((unsigned int)-[NSArray isEqualToString:](randomHosts, "isEqualToString:", CFSTR("ShadowsocksR")) & 1) != 0 )
    goto LABEL_51;
  v42 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v43 = -[NSString hasPrefix:](v42, "hasPrefix:", CFSTR("Hysteria"));
  objc_release(v42);
  objc_release(randomHosts);
  if ( (v43 & 1) == 0 )
  {
    v44 = (DLWServerObfsParameters *)objc_retainAutoreleasedReturnValue(-[DLWServer parseObfsParam](self, "parseObfsParam"));
    obfsParameters = self->_obfsParameters;
    self->_obfsParameters = v44;
    objc_release(obfsParameters);
    if ( !-[NSArray count](self->_randomHosts, "count") )
    {
      randomHosts = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
      if ( (unsigned int)-[NSArray isEqualToString:](randomHosts, "isEqualToString:", CFSTR("http")) )
      {
        v46 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
        if ( -[NSString isEqualToString:](v46, "isEqualToString:", CFSTR("VLESS")) )
        {
          objc_release(v46);
          objc_release(randomHosts);
        }
        else
        {
          v49 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
          v50 = -[NSString isEqualToString:](v49, "isEqualToString:", CFSTR("Vmess"));
          objc_release(v49);
          objc_release(v46);
          objc_release(randomHosts);
          if ( !v50 )
            return;
        }
        v52 = &stru_100735290;
        v51 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v52, 1));
        randomHosts = self->_randomHosts;
        self->_randomHosts = v51;
      }
LABEL_51:
      objc_release(randomHosts);
    }
  }
}
