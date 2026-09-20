// -[DLWPacketTunnelProvider wake] @ 0x100186c50 size=0x1a0
void __cdecl -[DLWPacketTunnelProvider wake](DLWPacketTunnelProvider *self, SEL a2)
{
  DLWLogger *v3; // x20
  void *v4; // x21
  DLWRuleManager *v5; // x20
  DLWMuxManager *v6; // x20
  double Current; // d8
  double v8; // d0
  DLWLogger *v9; // x20
  double v10; // d0
  NSObject *v11; // x20

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider defaultPath](self, "defaultPath"));
    -[DLWLogger log:format:](
      v3,
      "log:format:",
      2,
      CFSTR("tunnel provider wake tunnel network path status => %ld"),
      objc_msgSend(v4, "status"));
    objc_release(v4);
    objc_release(v3);
  }
  v5 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  -[DLWRuleManager markLowPowerWake](v5, "markLowPowerWake");
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(+[DLWMuxManager sharedInstance](&OBJC_CLASS___DLWMuxManager, "sharedInstance"));
  -[DLWMuxManager wake](v6, "wake");
  objc_release(v6);
  Current = CFAbsoluteTimeGetCurrent();
  -[DLWPacketTunnelProvider nextWakeCronEvaluationTime](self, "nextWakeCronEvaluationTime");
  if ( Current >= v8 )
  {
    -[DLWPacketTunnelProvider setNextWakeCronEvaluationTime:](self, "setNextWakeCronEvaluationTime:", Current + 60.0);
    v11 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
    dispatch_async(v11, &stru_10071D338);
    objc_release(v11);
  }
  else if ( byte_100804E10 == 1 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWPacketTunnelProvider nextWakeCronEvaluationTime](self, "nextWakeCronEvaluationTime");
    -[DLWLogger log:format:](
      v9,
      "log:format:",
      3,
      CFSTR("tunnel provider skip wake cron evaluation, remaining => %.3f"),
      v10 - Current);
    objc_release(v9);
  }
}