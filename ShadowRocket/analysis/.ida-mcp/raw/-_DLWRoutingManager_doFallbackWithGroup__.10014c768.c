// -[DLWRoutingManager doFallbackWithGroup:] @ 0x10014c768
void __cdecl -[DLWRoutingManager doFallbackWithGroup:](DLWRoutingManager *self, SEL a2, id a3)
{
  DLWGroup *v4; // x19
  DLWLogger *v5; // x20
  DLWSentinel *v6; // x20
  DLWGroup *v7; // x20
  DLWLogger *v8; // x20
  NSString *v9; // x21
  DLWRuleManager *v10; // x20
  DLWServer *v11; // x20
  __CFString *v12; // x0
  __CFString *v13; // x22
  __CFString *v14; // x23
  DLWGroup *v15; // x22
  id v16; // x23
  DLWLogger *v17; // x22
  DLWServer *v18; // x23
  DLWServer *v19; // x23
  DLWLogger *v20; // x24
  DLWGroup *v21; // x21
  NSString *v22; // x25
  id v23; // x26
  void *v24; // x27
  DLWRuleManager *v25; // x21

  v4 = (DLWGroup *)objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("route manager fallback server start"));
    objc_release(v5);
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager sentinel](self, "sentinel"));
  -[DLWSentinel increase](v6, "increase");
  objc_release(v6);
  if ( !v4
    || (v7 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager group](self, "group")), objc_release(v7), v7 == v4) )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager server](self, "server"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v11, "uuid"));
    v13 = v12;
    if ( !v12 )
      v12 = &stru_100735290;
    v14 = objc_retain(v12);
    objc_release(v13);
    objc_release(v11);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager group](self, "group"));
    v10 = (DLWRuleManager *)objc_retainAutoreleasedReturnValue(-[DLWGroup nextServerId:](v15, "nextServerId:", v14));
    objc_release(v14);
    objc_release(v15);
    if ( v10 )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
      v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "serverWithId:", v10));
      objc_release(v16);
      if ( v17 )
      {
        v18 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager server](self, "server"));
        objc_release(v18);
        if ( v17 != (DLWLogger *)v18 )
        {
          v19 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager server](self, "server"));
          -[DLWRoutingManager useServer:selected:](self, "useServer:selected:", v17, 0);
          if ( byte_100804E10 == 1 )
          {
            v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v21 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager group](self, "group"));
            v22 = objc_retainAutoreleasedReturnValue(-[DLWGroup name](v21, "name"));
            v23 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v19, "localizedDescription"));
            v24 = objc_retainAutoreleasedReturnValue(-[DLWLogger localizedDescription](v17, "localizedDescription"));
            -[DLWLogger log:format:](
              v20,
              "log:format:",
              3,
              CFSTR("route manager fallback group [%@] server %@ => %@"),
              v22,
              v23,
              v24);
            objc_release(v24);
            objc_release(v23);
            objc_release(v22);
            objc_release(v21);
            objc_release(v20);
          }
          v25 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
          -[DLWRuleManager reloadRouting](v25, "reloadRouting");
          objc_release(v25);
          objc_release(v19);
        }
      }
    }
    else
    {
      if ( byte_100804E10 != 1 )
        goto LABEL_19;
      v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("route manager fallback server uuid not found"));
    }
    objc_release(v17);
    goto LABEL_19;
  }
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWGroup name](v4, "name"));
    -[DLWLogger log:format:](
      v8,
      "log:format:",
      3,
      CFSTR("route manager fallback group dismatch easy mode group => %@"),
      v9);
    objc_release(v9);
    objc_release(v8);
  }
  -[DLWGroup next](v4, "next");
  v10 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  -[DLWRuleManager reloadRouting](v10, "reloadRouting");
LABEL_19:
  objc_release(v10);
  objc_release(v4);
}
