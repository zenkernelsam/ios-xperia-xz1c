// -[DLWPacketTunnelProvider updateSettingsWithCompletionHandler:] @ 0x1001899d0 size=0x2bc
void __cdecl -[DLWPacketTunnelProvider updateSettingsWithCompletionHandler:](
        DLWPacketTunnelProvider *self,
        SEL a2,
        id a3)
{
  id v4; // x19
  DLWLogger *v5; // x20
  DLWLogger *v6; // x0
  id inited; // x0
  __int64 v8; // x1
  NSObject *v9; // x20
  DLWLogger *v10; // x21
  id v11; // x21
  DLWLogger *v12; // x21
  DLWLogger *v13; // x22
  DLWLogger *v14; // x20
  _QWORD v15[4]; // [xsp+8h] [xbp-98h] BYREF
  id v16; // [xsp+28h] [xbp-78h]
  id v17; // [xsp+30h] [xbp-70h] BYREF
  _QWORD block[4]; // [xsp+38h] [xbp-68h] BYREF
  id v19; // [xsp+58h] [xbp-48h]
  id v20; // [xsp+60h] [xbp-40h] BYREF
  id location; // [xsp+68h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  if ( dispatch_get_specific(&off_10071D280) )
  {
    if ( !-[DLWPacketTunnelProvider isStopping](self, "isStopping") )
    {
      if ( byte_100804E10 )
      {
        v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v10, "log:format:", 2, CFSTR("tunnel provider start to prepare tunnel"));
        objc_release(v10);
      }
      v11 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
      -[DLWPacketTunnelProvider setSideStoreCompatibility:](
        self,
        "setSideStoreCompatibility:",
        objc_msgSend(v11, "boolForKey:", CFSTR("group.com.liguangming.SideStoreCompatibility")));
      objc_release(v11);
      v12 = (DLWLogger *)objc_retainAutoreleasedReturnValue(
                           +[NEPacketTunnelNetworkSettings rocketNetworkSettings](
                             &OBJC_CLASS___NEPacketTunnelNetworkSettings,
                             "rocketNetworkSettings"));
      if ( byte_100804E10 == 1 )
      {
        v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("tunnel provider start to set vpn network settings"));
        objc_release(v13);
      }
      objc_initWeak(&location, self);
      v15[0] = _NSConcreteStackBlock;
      v15[1] = 3254779904LL;
      v15[2] = sub_100189CF8;
      v15[3] = &unk_10071D428;
      objc_copyWeak(&v17, &location);
      v16 = objc_retain(v4);
      -[DLWPacketTunnelProvider setTunnelNetworkSettings:completionHandler:](
        self,
        "setTunnelNetworkSettings:completionHandler:",
        v12,
        v15);
      if ( byte_100804E10 == 1 )
      {
        v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v14, "log:format:", 3, CFSTR("tunnel provider vpn network settings pending"));
        objc_release(v14);
      }
      objc_release(v16);
      objc_destroyWeak(&v17);
      objc_destroyWeak(&location);
      v6 = v12;
      goto LABEL_13;
    }
    if ( byte_100804E10 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("tunnel provider skip stale vpn network settings request"));
      v6 = v5;
LABEL_13:
      objc_release(v6);
    }
  }
  else
  {
    inited = objc_initWeak(&location, self);
    v9 = (NSObject *)objc_retainAutoreleasedReturnValue((id)sub_100185E1C(inited, v8));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100189CAC;
    block[3] = &unk_100718538;
    objc_copyWeak(&v20, &location);
    v19 = objc_retain(v4);
    dispatch_async(v9, block);
    objc_release(v9);
    objc_release(v19);
    objc_destroyWeak(&v20);
    objc_destroyWeak(&location);
  }
  objc_release(v4);
}