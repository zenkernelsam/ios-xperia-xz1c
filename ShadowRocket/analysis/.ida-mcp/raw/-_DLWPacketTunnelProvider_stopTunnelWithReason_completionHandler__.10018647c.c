// -[DLWPacketTunnelProvider stopTunnelWithReason:completionHandler:] @ 0x10018647c size=0x234
void __cdecl __noreturn -[DLWPacketTunnelProvider stopTunnelWithReason:completionHandler:](
        DLWPacketTunnelProvider *self,
        SEL a2,
        signed __int64 a3,
        id a4)
{
  void (__fastcall **v6)(id); // x20
  DLWLogger *v7; // x22
  id v8; // x23
  NSDictionary *v9; // x23
  NSError *v10; // x22
  id v11; // x21
  unsigned int v12; // w22
  NSBundle *v13; // x21
  NSString *v14; // x22
  DLWNetworkUsage *v15; // x21
  NSErrorUserInfoKey v16; // [xsp+8h] [xbp-48h] BYREF
  const __CFString *v17; // [xsp+10h] [xbp-40h] BYREF

  v6 = (void (__fastcall **)(id))objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v8 = objc_retainAutoreleasedReturnValue(
           +[NETunnelProvider textWithProviderStopReason:](
             &OBJC_CLASS___NETunnelProvider,
             "textWithProviderStopReason:",
             a3));
    -[DLWLogger log:format:](v7, "log:format:", 2, CFSTR("tunnel provider stop tunnel with reason => %@"), v8);
    objc_release(v8);
    objc_release(v7);
  }
  -[DLWPacketTunnelProvider setProviderInitialized:](self, "setProviderInitialized:", 0);
  -[DLWPacketTunnelProvider setStopping:](self, "setStopping:", 1);
  v16 = NSLocalizedDescriptionKey;
  v17 = CFSTR("Tunnel startup was cancelled.");
  v9 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           &v17,
           &v16,
           1));
  v10 = objc_retainAutoreleasedReturnValue(
          +[NSError errorWithDomain:code:userInfo:](
            &OBJC_CLASS___NSError,
            "errorWithDomain:code:userInfo:",
            CFSTR("DLWPacketTunnelProviderErrorDomain"),
            -999,
            v9));
  objc_release(v9);
  sub_1001619A4(-[DLWPacketTunnelProvider completePendingStartWithError:](self, "completePendingStartWithError:", v10));
  -[DLWPacketTunnelProvider reloadAllWidgets](self, "reloadAllWidgets");
  if ( a3 != 1 )
  {
    v11 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v12 = (unsigned int)objc_msgSend(v11, "boolForKey:", CFSTR("group.com.liguangming.DisplayVpnStopMessageEnabled"));
    objc_release(v11);
    if ( v12 )
    {
      v13 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
      v14 = objc_retainAutoreleasedReturnValue(
              -[NSBundle localizedStringForKey:value:table:](
                v13,
                "localizedStringForKey:value:table:",
                CFSTR("Shadowrocket is stopped"),
                &stru_100735290,
                0));
      -[DLWPacketTunnelProvider showMessage:completionHandler:](
        self,
        "showMessage:completionHandler:",
        v14,
        &stru_10071D2C8);
      objc_release(v14);
      objc_release(v13);
    }
  }
  v15 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage save](v15, "save");
  objc_release(v15);
  if ( v6 )
    v6[2](v6);
  -[DLWPacketTunnelProvider cancelTunnelWithError:](self, "cancelTunnelWithError:", 0);
  exit(0);
}