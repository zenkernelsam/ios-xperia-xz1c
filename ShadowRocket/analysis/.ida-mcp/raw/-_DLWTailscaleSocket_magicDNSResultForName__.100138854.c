// -[DLWTailscaleSocket magicDNSResultForName:] @ 0x100138854
id __cdecl -[DLWTailscaleSocket magicDNSResultForName:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  __int64 v3; // x1
  id v4; // x19
  void *v5; // x20
  void *v6; // x21
  void *v7; // x21

  v4 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket magicDNSRecordForNameOnQueue:](self, "magicDNSRecordForNameOnQueue:", a3));
  if ( v4 )
  {
    v5 = (void *)objc_opt_new(&OBJC_CLASS___DLWDNSResult, v3);
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "ip4"));
    objc_msgSend(v5, "setIp4:", v6);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "ip6"));
    objc_msgSend(v5, "setIp6:", v7);
    objc_release(v7);
    objc_msgSend(v5, "setExpire:", CFAbsoluteTimeGetCurrent() + 60.0);
  }
  else
  {
    v5 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
