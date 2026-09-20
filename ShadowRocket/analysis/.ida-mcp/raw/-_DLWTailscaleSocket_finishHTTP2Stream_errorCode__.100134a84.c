// -[DLWTailscaleSocket finishHTTP2Stream:errorCode:] @ 0x100134a84
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTailscaleSocket finishHTTP2Stream:errorCode:](
        DLWTailscaleSocket *self,
        SEL a2,
        $B749BFEE43C7FDF5DE44FCEFD44C3428 *a3,
        unsigned int a4)
{
  __int64 v4; // x20
  signed __int64 var0; // x8
  id var3; // x0
  id var5; // x0
  DLWLogger *v10; // x22
  id v11; // x0
  NSData *v12; // x0
  __CFString *v13; // x0
  __CFString *v14; // x22
  __CFString *v15; // x20
  DLWLogger *v16; // x22
  const __CFString *v17; // x2
  signed __int64 mapPhase; // x24
  bool v19; // w23
  id v20; // x0
  id v21; // x0
  int login_state; // w0
  __int64 auth_url; // x21
  NSString *v24; // x22
  NSUInteger v25; // x23
  DLWLogger *v26; // x21
  __CFString *v27; // x0
  __CFString *v28; // x22
  __CFString *v29; // x21
  DLWLogger *v30; // x22
  signed __int64 v31; // x8
  DLWLogger *v32; // x21
  control_client *var1; // x21
  NSString *v34; // x22
  __int64 register_error; // x0
  const char *v36; // x21
  DLWLogger *v37; // x0
  DLWLogger *v38; // x22
  const char *v39; // x8
  NSString *registerFollowupURL; // x0
  DLWLogger *v41; // x20
  DLWLogger *v42; // x21
  NSString *v43; // x22
  DLWLogger *v44; // x21
  DLWLogger *v45; // x0
  DLWLogger *v46; // x22
  const char *v47; // x8
  DLWLogger *v48; // x21

  if ( !a3 )
    return;
  v4 = *(_QWORD *)&a4;
  var0 = a3->var0;
  if ( a3->var0 == 2 && self->_waitingForMapStreamCloseForReselect )
  {
    self->_waitingForMapStreamCloseForReselect = 0;
    a3->var1 = -1;
    var3 = a3->var3;
    a3->var2 = 0;
    a3->var3 = 0;
    objc_release(var3);
    var5 = a3->var5;
    a3->var5 = 0;
    objc_release(var5);
    a3->var4.var0 = 0;
    a3->var4.var1 = 0;
    a3->var4.var2 = 0;
    a3->var0 = 2;
    -[DLWTailscaleSocket updateControlWatchdogTimer](self, "updateControlWatchdogTimer");
    self->_mapSent = 0;
    self->_pendingEndpointMapRequest = 1;
    return;
  }
  if ( !a4 )
  {
    if ( a3->var2 != 200 )
    {
      v13 = (__CFString *)objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithData:encoding:", a3->var3, 4);
      v14 = v13;
      if ( !v13 )
        v13 = CFSTR("<non-utf8>");
      v15 = objc_retain(v13);
      objc_release(v14);
      if ( byte_100804E10 == 1 )
      {
        v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v16,
          "log:format:",
          0,
          CFSTR("tailscale: HTTP/2 stream %d returned %ld: %@"),
          (unsigned int)a3->var1,
          a3->var2,
          v15);
        objc_release(v16);
      }
      v17 = CFSTR("control HTTP/2 status error");
      goto LABEL_20;
    }
    if ( var0 != 2 )
    {
      if ( var0 != 1 )
        return;
      v11 = a3->var3;
      if ( v11 )
        v12 = (NSData *)objc_retain(v11);
      else
        v12 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
      v15 = (__CFString *)v12;
      a3->var1 = -1;
      v20 = a3->var3;
      a3->var2 = 0;
      a3->var3 = 0;
      objc_release(v20);
      v21 = a3->var5;
      a3->var5 = 0;
      objc_release(v21);
      a3->var4.var0 = 0;
      a3->var4.var1 = 0;
      a3->var4.var2 = 0;
      a3->var0 = 1;
      self->_registerSent = 0;
      self->_lastControlActivityTime = CFAbsoluteTimeGetCurrent();
      -[DLWTailscaleSocket updateControlWatchdogTimer](self, "updateControlWatchdogTimer");
      if ( (tailscale_client_process_register_response(
              self->_tc,
              -[__CFString bytes](objc_retainAutorelease(v15), "bytes"),
              -[__CFString length](v15, "length"))
          & 0x80000000) != 0 )
      {
        v27 = (__CFString *)objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithData:encoding:", v15, 4);
        v28 = v27;
        if ( !v27 )
          v27 = CFSTR("<non-utf8>");
        v29 = objc_retain(v27);
        objc_release(v28);
        if ( byte_100804E10 == 1 )
        {
          v30 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](
            v30,
            "log:format:",
            0,
            CFSTR("tailscale: failed to process register response: %@"),
            v29);
          objc_release(v30);
        }
        -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("control register response failed"));
        objc_release(v29);
        goto LABEL_21;
      }
      login_state = control_get_login_state(self->_tc->var1);
      switch ( login_state )
      {
        case 5:
          -[DLWTailscaleSocket stopRegisterFollowupTimer](self, "stopRegisterFollowupTimer");
          register_error = control_get_register_error(self->_tc->var1);
          if ( byte_100804E10 == 1 )
          {
            v36 = (const char *)register_error;
            v37 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v38 = v37;
            v39 = "unknown error";
            if ( v36 )
              v39 = v36;
            -[DLWLogger log:format:](v37, "log:format:", 0, CFSTR("tailscale: register failed: %s"), v39);
            objc_release(v38);
          }
          v17 = CFSTR("tailscale register failed");
          break;
        case 4:
          -[DLWTailscaleSocket stopRegisterFollowupTimer](self, "stopRegisterFollowupTimer");
          if ( -[DLWTailscaleSocket beginNodeKeyRotation](self, "beginNodeKeyRotation") )
          {
            if ( byte_100804E10 )
            {
              v32 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](
                v32,
                "log:format:",
                2,
                CFSTR("tailscale: node key expired; retrying register with a new node key"));
              objc_release(v32);
            }
            var1 = self->_tc->var1;
            v34 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket controlURL](self, "controlURL"));
            LOBYTE(var1) = control_start_ts2021_login(
                             (int)var1,
                             (char *)-[NSString UTF8String](objc_retainAutorelease(v34), "UTF8String"));
            objc_release(v34);
            if ( ((unsigned __int8)var1 & 1) != 0 )
            {
              -[DLWTailscaleSocket sendRegisterRequest](self, "sendRegisterRequest");
              goto LABEL_21;
            }
            if ( byte_100804E10 == 1 )
            {
              v44 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](
                v44,
                "log:format:",
                0,
                CFSTR("tailscale: failed to restart TS2021 login for node key rotation"));
              objc_release(v44);
            }
            v17 = CFSTR("tailscale node key rotation start failed");
          }
          else
          {
            if ( byte_100804E10 )
            {
              v42 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](
                v42,
                "log:format:",
                0,
                CFSTR("tailscale: node key expired again during rotation"));
              objc_release(v42);
            }
            v17 = CFSTR("tailscale node key rotation failed");
          }
          break;
        case 1:
          auth_url = control_get_auth_url(self->_tc->var1);
          v24 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket authKey](self, "authKey"));
          v25 = -[NSString length](v24, "length");
          objc_release(v24);
          if ( !v25 )
          {
            if ( auth_url )
              v43 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", auth_url));
            else
              v43 = 0;
            objc_storeStrong((id *)&self->_registerFollowupURL, v43);
            if ( auth_url )
              objc_release(v43);
            if ( byte_100804E10 == 1 )
            {
              v45 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v46 = v45;
              v47 = "";
              if ( auth_url )
                v47 = (const char *)auth_url;
              -[DLWLogger log:format:](v45, "log:format:", 1, CFSTR("tailscale: needs auth: %s"), v47);
              objc_release(v46);
            }
            -[DLWTailscaleSocket scheduleRegisterFollowupRetry](self, "scheduleRegisterFollowupRetry");
            goto LABEL_21;
          }
          if ( byte_100804E10 == 1 )
          {
            v26 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            -[DLWLogger log:format:](
              v26,
              "log:format:",
              0,
              CFSTR("tailscale: auth key was rejected; interactive login required"));
            objc_release(v26);
          }
          v17 = CFSTR("tailscale auth failed");
          break;
        default:
          if ( login_state != 3 || !self->_sessionStarted || self->_mapSent )
            goto LABEL_21;
          if ( -[DLWTailscaleSocket commitPendingNodeKeyRotation](self, "commitPendingNodeKeyRotation") )
          {
            registerFollowupURL = self->_registerFollowupURL;
            self->_registerFollowupURL = 0;
            objc_release(registerFollowupURL);
            -[DLWTailscaleSocket stopRegisterFollowupTimer](self, "stopRegisterFollowupTimer");
            -[DLWTailscaleSocket sendMapRequest](self, "sendMapRequest");
            goto LABEL_21;
          }
          if ( byte_100804E10 == 1 )
          {
            v48 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            -[DLWLogger log:format:](v48, "log:format:", 0, CFSTR("tailscale: failed to commit rotated node key"));
            objc_release(v48);
          }
          v17 = CFSTR("tailscale node key rotation commit failed");
          break;
      }
LABEL_20:
      -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", v17);
LABEL_21:
      objc_release(v15);
      return;
    }
    mapPhase = self->_mapPhase;
    -[DLWTailscaleSocket processMapResponseBodyForStream:final:](self, "processMapResponseBodyForStream:final:", a3, 1);
    if ( self->_pendingCloseAfterH2 )
      return;
    v19 = self->_pendingResolvedExitMapRequest || self->_pendingEndpointMapRequest;
    sub_10012D188(a3);
    a3->var0 = 2;
    -[DLWTailscaleSocket updateControlWatchdogTimer](self, "updateControlWatchdogTimer");
    self->_mapSent = 0;
    if ( !self->_sessionStarted )
    {
      self->_mapUpdateRequestInFlight = 0;
      return;
    }
    if ( mapPhase == 1 )
    {
      self->_mapUpdateRequestInFlight = 0;
      self->_selfAdvertised = 1;
      v31 = 2;
    }
    else
    {
      if ( mapPhase )
      {
        if ( byte_100804E10 == 1 )
        {
          v41 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](
            v41,
            "log:format:",
            2,
            CFSTR("tailscale: map stream closed normally, reopening status=%ld bytes=%lu pending_refresh=%d"),
            a3->var2,
            objc_msgSend(a3->var3, "length"),
            v19);
          objc_release(v41);
        }
        self->_mapUpdateRequestInFlight = 0;
        if ( v19 )
        {
          self->_pendingResolvedExitMapRequest = 0;
          self->_pendingEndpointMapRequest = 0;
        }
        goto LABEL_62;
      }
      self->_mapUpdateRequestInFlight = 0;
      v31 = 1;
    }
    self->_mapPhase = v31;
LABEL_62:
    -[DLWTailscaleSocket sendMapRequest](self, "sendMapRequest");
    return;
  }
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v10,
      "log:format:",
      0,
      CFSTR("tailscale: HTTP/2 stream %d closed with error %u"),
      (unsigned int)a3->var1,
      v4);
    objc_release(v10);
  }
  -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("control HTTP/2 stream error"));
}
