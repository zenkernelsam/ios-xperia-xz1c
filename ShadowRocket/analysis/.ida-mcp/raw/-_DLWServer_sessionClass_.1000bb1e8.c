// -[DLWServer sessionClass] @ 0x1000bb1e8 size=0x3e4
Class __cdecl -[DLWServer sessionClass](DLWServer *self, SEL a2)
{
  __objc2_class **v3; // x8
  NSString *v4; // x20
  unsigned __int8 v5; // w21
  NSString *v6; // x20
  unsigned __int8 v7; // w21
  NSString *v8; // x20
  unsigned __int8 v9; // w21
  NSString *v11; // x20
  unsigned __int8 v12; // w21
  NSString *v13; // x20
  unsigned __int8 v14; // w21
  NSString *v15; // x20
  NSString *v16; // x21
  unsigned __int8 v17; // w22
  NSString *v18; // x20
  unsigned __int8 v19; // w21
  NSString *v20; // x20
  unsigned __int8 v21; // w21
  NSString *v22; // x20
  unsigned __int8 v23; // w21
  NSString *v24; // x20
  unsigned __int8 v25; // w21
  NSString *v26; // x20
  unsigned int v27; // w21
  id v28; // x19
  unsigned int v29; // w20
  __objc2_class **v30; // x9
  NSString *v31; // x19

  if ( -[DLWServer supportsHTTP2](self, "supportsHTTP2") )
  {
    v3 = &classRef_DLWHTTP2Session;
    return (Class)objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue((id)objc_opt_class(*v3)));
  }
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  v5 = -[NSString isEqualToString:](v4, "isEqualToString:", CFSTR("kcptun"));
  objc_release(v4);
  if ( (v5 & 1) != 0 )
  {
    v3 = &classRef_DLWKcpSession;
    return (Class)objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue((id)objc_opt_class(*v3)));
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  v7 = -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("cloak"));
  objc_release(v6);
  if ( (v7 & 1) != 0 )
  {
    v3 = &classRef_DLWCloakSession;
    return (Class)objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue((id)objc_opt_class(*v3)));
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  if ( -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR("gost")) )
  {
    objc_release(v8);
LABEL_10:
    v3 = &classRef_DLWGostSession;
    return (Class)objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue((id)objc_opt_class(*v3)));
  }
  v9 = -[DLWServer supportsTrojan](self, "supportsTrojan");
  objc_release(v8);
  if ( (v9 & 1) != 0 )
    goto LABEL_10;
  v11 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v12 = -[NSString hasPrefix:](v11, "hasPrefix:", CFSTR("Hysteria"));
  objc_release(v11);
  if ( (v12 & 1) != 0 )
  {
    v3 = &classRef_DLWHysteriaSession;
    return (Class)objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue((id)objc_opt_class(*v3)));
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v14 = -[NSString isEqualToString:](v13, "isEqualToString:", CFSTR("HTTP3"));
  objc_release(v13);
  if ( (v14 & 1) != 0 )
  {
    v3 = &classRef_DLWHTTP3Session;
    return (Class)objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue((id)objc_opt_class(*v3)));
  }
  v15 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  if ( -[NSString isEqualToString:](v15, "isEqualToString:", CFSTR("TUIC")) )
  {
    objc_release(v15);
LABEL_19:
    v3 = &classRef_DLWTUICSession;
    return (Class)objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue((id)objc_opt_class(*v3)));
  }
  v16 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v17 = -[NSString isEqualToString:](v16, "isEqualToString:", CFSTR("Juicity"));
  objc_release(v16);
  objc_release(v15);
  if ( (v17 & 1) != 0 )
    goto LABEL_19;
  v18 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v19 = -[NSString isEqualToString:](v18, "isEqualToString:", CFSTR("Mieru"));
  objc_release(v18);
  if ( (v19 & 1) != 0 )
  {
    v3 = &classRef_DLWMieruSession;
  }
  else
  {
    v20 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    v21 = -[NSString isEqualToString:](v20, "isEqualToString:", CFSTR("SSH"));
    objc_release(v20);
    if ( (v21 & 1) != 0 )
    {
      v3 = &classRef_DLWSSHSession;
    }
    else
    {
      v22 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
      v23 = -[NSString isEqualToString:](v22, "isEqualToString:", CFSTR("AnyTLS"));
      objc_release(v22);
      if ( (v23 & 1) != 0 )
      {
        v3 = &classRef_DLWAnyTLSSession;
      }
      else if ( +[DLWSudokuConfig usesNativeMuxForServer:](
                  &OBJC_CLASS___DLWSudokuConfig,
                  "usesNativeMuxForServer:",
                  self) )
      {
        v3 = &classRef_DLWSudokuSession;
      }
      else
      {
        v24 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
        v25 = -[NSString isEqualToString:](v24, "isEqualToString:", CFSTR("Snell"));
        objc_release(v24);
        if ( (v25 & 1) != 0 )
        {
          v3 = &classRef_DLWSnellSession;
        }
        else
        {
          v26 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
          v27 = -[NSString isEqualToString:](v26, "isEqualToString:", CFSTR("TrustTunnel"));
          objc_release(v26);
          if ( v27 )
          {
            v28 = objc_retainAutoreleasedReturnValue(-[DLWServer alpns](self, "alpns"));
            v29 = (unsigned int)objc_msgSend(v28, "containsObject:", CFSTR("h3"));
            objc_release(v28);
            v3 = &classRef_DLWTrustTunnelSession;
            v30 = &classRef_DLWTrustTunnel3Session;
          }
          else
          {
            v31 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
            v29 = -[NSString isEqualToString:](v31, "isEqualToString:", CFSTR("xhttp"));
            objc_release(v31);
            v3 = &classRef_DLWV2raySession;
            v30 = &classRef_DLWXHTTPSession;
          }
          if ( v29 )
            v3 = v30;
        }
      }
    }
  }
  return (Class)objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue((id)objc_opt_class(*v3)));
}