// -[DLWRoutingManager useServer:selected:] @ 0x10014a070
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWRoutingManager useServer:selected:](DLWRoutingManager *self, SEL a2, id a3, bool a4)
{
  _BOOL8 v4; // x21
  DLWServer *v6; // x19
  __int64 v7; // x0
  DLWServer *v8; // x22
  id v9; // x23
  __int64 v10; // x0
  DLWServer *v11; // x0
  DLWServer *v12; // x2
  __int64 v13; // x0
  char isKindOfClass; // w23
  DLWServer *v15; // x23
  DLWServer *v16; // x21
  DLWLogger *v17; // x21
  DLWServer *v18; // x22
  id v19; // x23
  DLWServerNotify *v20; // x21
  DLWServer *v21; // x20
  NSString *v22; // x22
  __int64 v23; // x0
  DLWPacketTunnelProvider *v24; // x20

  v4 = a4;
  v6 = (DLWServer *)objc_retain(a3);
  v7 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v6, v7) & 1) != 0 )
  {
    v8 = -[DLWServer initWithDictionary:](objc_alloc(&OBJC_CLASS___DLWServer), "initWithDictionary:", v6);
    if ( v8 )
    {
      -[DLWRoutingManager setServer:](self, "setServer:", v8);
      v9 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
      objc_msgSend(v9, "useServerOrGroup:selected:", v8, v4);
      objc_release(v9);
    }
  }
  else
  {
    v10 = objc_opt_class(&OBJC_CLASS___DLWServer);
    if ( (objc_opt_isKindOfClass(v6, v10) & 1) != 0 )
    {
      -[DLWRoutingManager setServer:](self, "setServer:", v6);
      v11 = (DLWServer *)objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
      v8 = v11;
      v12 = v6;
    }
    else
    {
      v13 = objc_opt_class(&OBJC_CLASS___NSString);
      isKindOfClass = objc_opt_isKindOfClass(v6, v13);
      v11 = (DLWServer *)objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
      v8 = v11;
      if ( (isKindOfClass & 1) != 0 )
      {
        v15 = objc_retainAutoreleasedReturnValue(-[DLWServer serverWithId:](v11, "serverWithId:", v6));
        objc_release(v6);
        objc_release(v8);
        -[DLWRoutingManager setServer:](self, "setServer:", v15);
        v8 = (DLWServer *)objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
        -[DLWServer useServerOrGroup:selected:](v8, "useServerOrGroup:selected:", v15, v4);
        v6 = v15;
        goto LABEL_10;
      }
      v12 = 0;
    }
    -[DLWServer useServerOrGroup:selected:](v11, "useServerOrGroup:selected:", v12, v4);
  }
LABEL_10:
  objc_release(v8);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager server](self, "server"));
  objc_release(v16);
  if ( v16 )
  {
    if ( byte_100804E10 == 1 )
    {
      v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager server](self, "server"));
      v19 = objc_retainAutoreleasedReturnValue(-[DLWServer logDescription](v18, "logDescription"));
      -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("route manager notify current server => %@"), v19);
      objc_release(v19);
      objc_release(v18);
      objc_release(v17);
    }
    v20 = objc_retainAutoreleasedReturnValue(+[DLWServerNotify sharedInstance](&OBJC_CLASS___DLWServerNotify, "sharedInstance"));
    v21 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager server](self, "server"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v21, "uuid"));
    -[DLWServerNotify sendServerId:](v20, "sendServerId:", v22);
    objc_release(v22);
    objc_release(v21);
    objc_release(v20);
  }
  v23 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v6, v23) & 1) == 0 )
  {
    v24 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
    -[DLWPacketTunnelProvider reloadAllTimelines](v24, "reloadAllTimelines");
    objc_release(v24);
  }
  objc_release(v6);
}
