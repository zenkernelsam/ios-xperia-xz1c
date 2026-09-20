// -[DLWRoutingManager parseRoutingType] @ 0x10014c0fc
signed __int64 __cdecl -[DLWRoutingManager parseRoutingType](DLWRoutingManager *self, SEL a2)
{
  DLWLogger *v3; // x0
  DLWLogger *v4; // x19
  const __CFString *v5; // x3
  signed __int64 v6; // x20
  DLWSceneItem *v7; // x19
  DLWSceneItem *v8; // x21
  NSString *v9; // x22
  NSUInteger v10; // x19
  DLWSceneItem *v11; // x0
  DLWSceneItem *v12; // x23
  DLWLogger *v13; // x0
  NSString *v14; // x19
  unsigned int v15; // w21
  DLWSceneItem *v16; // x21
  NSString *v17; // x22
  unsigned int v18; // w23
  const __CFString *v19; // x21
  DLWSceneItem *v20; // x20
  NSString *v21; // x21
  unsigned int v22; // w22
  DLWLogger *v23; // x22
  NSString *v24; // x19
  unsigned int v25; // w20

  if ( !-[DLWRoutingManager broken](self, "broken") )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
    objc_release(v7);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem remark](v8, "remark"));
      v10 = -[NSString length](v9, "length");
      v11 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
      v12 = v11;
      if ( v10 )
        v13 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem remark](v11, "remark"));
      else
        v13 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem value](v11, "value"));
      v4 = v13;
      objc_release(v12);
      objc_release(v9);
      objc_release(v8);
      v16 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
      v17 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem routing](v16, "routing"));
      v18 = -[NSString isEqualToString:](v17, "isEqualToString:", CFSTR("Proxy"));
      objc_release(v17);
      objc_release(v16);
      if ( v18 )
      {
        v6 = 1;
        if ( (byte_100804E10 & 1) == 0 )
          goto LABEL_23;
        v19 = CFSTR("route manager scene [%@] global routing => proxy");
      }
      else
      {
        v20 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
        v21 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem routing](v20, "routing"));
        v22 = -[NSString isEqualToString:](v21, "isEqualToString:", CFSTR("Direct"));
        objc_release(v21);
        objc_release(v20);
        if ( v22 )
          v19 = CFSTR("route manager scene [%@] global routing => direct");
        else
          v19 = CFSTR("route manager scene [%@] global routing => config");
        if ( v22 )
          v6 = 2;
        else
          v6 = 0;
        if ( byte_100804E10 != 1 )
          goto LABEL_23;
      }
      v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v23, "log:format:", 3, v19, v4);
      objc_release(v23);
      goto LABEL_23;
    }
    v14 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager routing](self, "routing"));
    v15 = -[NSString isEqualToString:](v14, "isEqualToString:", CFSTR("Proxy"));
    objc_release(v14);
    if ( v15 )
    {
      if ( byte_100804E10 != 1 )
        return 1;
      v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v4, "log:format:", 3, CFSTR("route manager global routing => proxy"));
      v6 = 1;
      goto LABEL_23;
    }
    v24 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager routing](self, "routing"));
    v25 = -[NSString isEqualToString:](v24, "isEqualToString:", CFSTR("Direct"));
    objc_release(v24);
    if ( !v25 )
    {
      if ( !byte_100804E10 )
        return 0;
      v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v4, "log:format:", 3, CFSTR("route manager global routing => config"));
      v6 = 0;
      goto LABEL_23;
    }
    if ( byte_100804E10 )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v4 = v3;
      v5 = CFSTR("route manager global routing => direct");
      goto LABEL_4;
    }
    return 2;
  }
  if ( byte_100804E10 != 1 )
    return 2;
  v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
  v4 = v3;
  v5 = CFSTR("route manager global routing is broken => direct");
LABEL_4:
  -[DLWLogger log:format:](v3, "log:format:", 3, v5);
  v6 = 2;
LABEL_23:
  objc_release(v4);
  return v6;
}
