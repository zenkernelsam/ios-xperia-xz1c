// -[DLWTailscaleSocket handleControlJSONBytes:length:] @ 0x1001358d0
void __cdecl -[DLWTailscaleSocket handleControlJSONBytes:length:](
        DLWTailscaleSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  NSData *v7; // x22
  id v8; // x23
  __int64 v9; // x0
  id v10; // x24
  void *v11; // x25
  __int64 v12; // x0
  unsigned __int8 v13; // w27
  int login_state; // w0
  NSString *v15; // x20
  NSUInteger v16; // x21
  DLWLogger *v17; // x20
  __CFString *v18; // x0
  __CFString *v19; // x21
  __CFString *v20; // x20
  DLWLogger *v21; // x21
  __int64 netmap; // x0
  __int64 v23; // x20
  unsigned int v24; // w0
  void *v25; // x0
  void *v26; // x27
  id v27; // x0
  void *v28; // x26
  __int64 v29; // x0
  id v30; // x27
  void *v31; // x26
  void *v32; // x0
  void *v33; // x25
  __int64 v34; // x0
  void *v35; // [xsp+10h] [xbp-60h]
  __int64 v36; // [xsp+18h] [xbp-58h] BYREF

  if ( !a4 || !a3 || !self->_tc )
    return;
  self->_lastControlActivityTime = CFAbsoluteTimeGetCurrent();
  -[DLWTailscaleSocket updateControlWatchdogTimer](self, "updateControlWatchdogTimer");
  if ( a4 > 0x100 )
  {
    if ( (tailscale_client_process_control_json(self->_tc, a3, a4) & 0x80000000) != 0 )
    {
LABEL_23:
      v18 = (__CFString *)objc_msgSend(
                            objc_alloc((Class)&OBJC_CLASS___NSString),
                            "initWithBytes:length:encoding:",
                            a3,
                            a4,
                            4);
      v19 = v18;
      if ( !v18 )
        v18 = CFSTR("<non-utf8>");
      v20 = objc_retain(v18);
      objc_release(v19);
      if ( byte_100804E10 == 1 )
      {
        v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v21, "log:format:", 0, CFSTR("tailscale: failed to process control JSON: %@"), v20);
        objc_release(v21);
      }
      -[DLWTailscaleSocket closeControlPlaneAndScheduleReconnectWithReason:](
        self,
        "closeControlPlaneAndScheduleReconnectWithReason:",
        CFSTR("control JSON processing failed"));
      objc_release(v20);
      return;
    }
LABEL_16:
    -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
    goto LABEL_17;
  }
  v7 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a3, a4));
  v36 = 0;
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSJSONSerialization JSONObjectWithData:options:error:](
           &OBJC_CLASS___NSJSONSerialization,
           "JSONObjectWithData:options:error:",
           v7,
           0,
           &v36));
  if ( v36 || (v9 = objc_opt_class(&OBJC_CLASS___NSDictionary), (objc_opt_isKindOfClass(v8, v9) & 1) == 0) )
  {
    v13 = 0;
  }
  else
  {
    v10 = objc_retain(v8);
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKeyedSubscript:", CFSTR("KeepAlive")));
    if ( objc_msgSend(v10, "count") == (void *)1
      && (v12 = objc_opt_class(&OBJC_CLASS___NSNumber), (objc_opt_isKindOfClass(v11, v12) & 1) != 0)
      && ((unsigned int)objc_msgSend(v11, "boolValue") & 1) != 0 )
    {
      v13 = 1;
    }
    else if ( objc_msgSend(v10, "count") == (void *)1 )
    {
      v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKeyedSubscript:", CFSTR("NetMap")));
      v26 = v25;
      if ( v25 )
        v27 = objc_retain(v25);
      else
        v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKeyedSubscript:", CFSTR("MapResponse")));
      v28 = v27;
      objc_release(v26);
      v29 = objc_opt_class(&OBJC_CLASS___NSDictionary);
      if ( (objc_opt_isKindOfClass(v28, v29) & 1) != 0 )
      {
        v35 = v28;
        v30 = objc_retain(v28);
        v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v30, "objectForKeyedSubscript:", CFSTR("KeepAlive")));
        v32 = v11;
        v33 = v30;
        objc_release(v32);
        if ( objc_msgSend(v30, "count") == (void *)1
          && (v34 = objc_opt_class(&OBJC_CLASS___NSNumber), (objc_opt_isKindOfClass(v31, v34) & 1) != 0) )
        {
          v13 = (unsigned __int8)objc_msgSend(v31, "boolValue");
        }
        else
        {
          v13 = 0;
        }
        objc_release(v33);
        v11 = v31;
        v28 = v35;
      }
      else
      {
        v13 = 0;
      }
      objc_release(v28);
    }
    else
    {
      v13 = 0;
    }
    objc_release(v11);
    objc_release(v10);
  }
  objc_release(v8);
  objc_release(v7);
  if ( (tailscale_client_process_control_json(self->_tc, a3, a4) & 0x80000000) != 0 )
    goto LABEL_23;
  if ( (v13 & 1) == 0 )
    goto LABEL_16;
LABEL_17:
  login_state = control_get_login_state(self->_tc->var1);
  if ( login_state == 3 )
  {
    if ( !self->_mapSent )
      -[DLWTailscaleSocket sendMapRequest](self, "sendMapRequest");
  }
  else if ( login_state == 1 )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket authKey](self, "authKey"));
    v16 = -[NSString length](v15, "length");
    objc_release(v15);
    if ( v16 )
    {
      if ( byte_100804E10 == 1 )
      {
        v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v17,
          "log:format:",
          0,
          CFSTR("tailscale: auth key was rejected; interactive login required"));
        objc_release(v17);
      }
      -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("tailscale auth failed"));
      return;
    }
  }
  netmap = tailscale_client_get_netmap(self->_tc);
  if ( netmap )
  {
    v23 = netmap;
    -[DLWTailscaleSocket refreshMagicDNSRecordsWithNetmap:](self, "refreshMagicDNSRecordsWithNetmap:", netmap);
    -[DLWTailscaleSocket refreshWGConfig](self, "refreshWGConfig");
    if ( !self->_preferredDERP )
    {
      LOWORD(v24) = *(_WORD *)(v23 + 432);
      if ( (_WORD)v24
        || (v24 = -[DLWTailscaleSocket preferredDERPRegionWithNetmap:](self, "preferredDERPRegionWithNetmap:", v23)) != 0 )
      {
        self->_preferredDERP = v24;
      }
    }
    if ( -[DLWTailscaleSocket selectExitNodeIfNeededWithNetmap:](self, "selectExitNodeIfNeededWithNetmap:", v23)
      && self->_mapPhase == 2 )
    {
      self->_pendingResolvedExitMapRequest = 1;
      -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
    }
  }
}
