// -[DLWTailscaleSocket performRegisterFollowupRetry] @ 0x10013285c
void __cdecl -[DLWTailscaleSocket performRegisterFollowupRetry](DLWTailscaleSocket *self, SEL a2)
{
  tailscale_client *tc; // x8
  DLWLogger *v4; // x20

  if ( -[NSString length](self->_registerFollowupURL, "length")
    && (tc = self->_tc) != 0
    && self->_sessionStarted
    && !self->_sessionDealloc
    && self->_h2Session
    && self->_controlConnection
    && self->_controlHTTPUpgraded
    && !self->_registerSent
    && !self->_mapSent )
  {
    if ( (unsigned int)control_get_login_state(tc->var1) - 3 > 0xFFFFFFFD )
    {
      if ( byte_100804E10 == 1 )
      {
        v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v4, "log:format:", 2, CFSTR("tailscale: retrying register follow-up"));
        objc_release(v4);
      }
      -[DLWTailscaleSocket sendRegisterRequest](self, "sendRegisterRequest");
    }
    else
    {
      -[DLWTailscaleSocket stopRegisterFollowupTimer](self, "stopRegisterFollowupTimer");
    }
  }
  else
  {
    -[DLWTailscaleSocket scheduleRegisterFollowupRetry](self, "scheduleRegisterFollowupRetry");
  }
}
