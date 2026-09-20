// -[DLWPacketTunnelProvider handleAppMessage:completionHandler:] @ 0x10018a278 size=0x258
void __cdecl -[DLWPacketTunnelProvider handleAppMessage:completionHandler:](
        DLWPacketTunnelProvider *self,
        SEL a2,
        id a3,
        id a4)
{
  void (__fastcall **v6)(id, id); // x19
  id v7; // x20
  DLWLogger *v8; // x21
  void *v9; // x22
  NSNumber *v10; // x21
  NSNumber **v11; // x2
  const __CFString **v12; // x3
  NSDictionary *v13; // x22
  id v14; // x23
  const __CFString *v15; // [xsp+8h] [xbp-68h] BYREF
  NSNumber *v16; // [xsp+10h] [xbp-60h] BYREF
  const __CFString *v17; // [xsp+18h] [xbp-58h] BYREF
  NSNumber *v18; // [xsp+20h] [xbp-50h] BYREF
  const __CFString *v19; // [xsp+28h] [xbp-48h] BYREF
  NSNumber *v20; // [xsp+30h] [xbp-40h] BYREF

  v6 = (void (__fastcall **)(id, id))objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWMessageChannel messageObjectWithData:](&OBJC_CLASS___DLWMessageChannel, "messageObjectWithData:", a3));
  if ( v7 )
  {
    if ( -[DLWPacketTunnelProvider isProviderInitialized](self, "isProviderInitialized")
      && !-[DLWPacketTunnelProvider isStopping](self, "isStopping") )
    {
      -[DLWPacketTunnelProvider parsePacketTunnelMessage:](self, "parsePacketTunnelMessage:", v7);
      v15 = CFSTR("ok");
      v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
      v16 = v10;
      v11 = &v16;
      v12 = &v15;
    }
    else
    {
      if ( byte_100804E10 == 1 )
      {
        v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "objectForKeyedSubscript:", CFSTR("action")));
        -[DLWLogger log:format:](
          v8,
          "log:format:",
          1,
          CFSTR("tunnel provider reject app message before initialization or after stop => %@"),
          v9);
        objc_release(v9);
        objc_release(v8);
      }
      v17 = CFSTR("ok");
      v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
      v18 = v10;
      v11 = &v18;
      v12 = &v17;
    }
  }
  else
  {
    v19 = CFSTR("ok");
    v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
    v20 = v10;
    v11 = &v20;
    v12 = &v19;
  }
  v13 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v11,
            v12,
            1));
  v14 = objc_retainAutoreleasedReturnValue(
          +[DLWMessageChannel dataWithMessage:channel:](
            &OBJC_CLASS___DLWMessageChannel,
            "dataWithMessage:channel:",
            v13,
            CFSTR("tunnel")));
  v6[2](v6, v14);
  objc_release(v14);
  objc_release(v13);
  objc_release(v10);
  objc_release(v7);
  objc_release(v6);
}