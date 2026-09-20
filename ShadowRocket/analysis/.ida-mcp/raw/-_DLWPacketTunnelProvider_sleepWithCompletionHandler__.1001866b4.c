// -[DLWPacketTunnelProvider sleepWithCompletionHandler:] @ 0x1001866b4 size=0x200
void __cdecl -[DLWPacketTunnelProvider sleepWithCompletionHandler:](DLWPacketTunnelProvider *self, SEL a2, id a3)
{
  void (__fastcall **v4)(_QWORD); // x19
  DLWLogger *v5; // x21
  void *v6; // x22
  DLWMuxManager *v7; // x21
  id v8; // x21
  unsigned int v9; // w22
  DLWLogger *v10; // x21
  id v11; // x21
  unsigned int v12; // w22
  NSBundle *v13; // x21
  NSString *v14; // x22

  v4 = (void (__fastcall **)(_QWORD))objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider defaultPath](self, "defaultPath"));
    -[DLWLogger log:format:](
      v5,
      "log:format:",
      2,
      CFSTR("tunnel provider sleep tunnel network path status => %ld"),
      objc_msgSend(v6, "status"));
    objc_release(v6);
    objc_release(v5);
  }
  v7 = objc_retainAutoreleasedReturnValue(+[DLWMuxManager sharedInstance](&OBJC_CLASS___DLWMuxManager, "sharedInstance"));
  -[DLWMuxManager sleep](v7, "sleep");
  objc_release(v7);
  v8 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v9 = (unsigned int)objc_msgSend(v8, "boolForKey:", CFSTR("group.com.liguangming.OnDemandDisconnectOnSleepKey"));
  objc_release(v8);
  if ( v9 )
  {
    if ( byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("tunnel provider disconnect on sleep!!!"));
      objc_release(v10);
    }
    v11 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v12 = (unsigned int)objc_msgSend(v11, "boolForKey:", CFSTR("group.com.liguangming.DisconnectOnSleepMessageKey"));
    objc_release(v11);
    if ( v12 )
    {
      v13 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
      v14 = objc_retainAutoreleasedReturnValue(
              -[NSBundle localizedStringForKey:value:table:](
                v13,
                "localizedStringForKey:value:table:",
                CFSTR("Disconnect the VPN while the device is sleeping."),
                &stru_100735290,
                0));
      -[DLWPacketTunnelProvider showMessage:completionHandler:](
        self,
        "showMessage:completionHandler:",
        v14,
        &stru_10071D2E8);
      objc_release(v14);
      objc_release(v13);
    }
    -[DLWPacketTunnelProvider stopTunnelWithReason:completionHandler:](
      self,
      "stopTunnelWithReason:completionHandler:",
      0,
      v4);
  }
  else if ( v4 )
  {
    v4[2](v4);
  }
  objc_release(v4);
}