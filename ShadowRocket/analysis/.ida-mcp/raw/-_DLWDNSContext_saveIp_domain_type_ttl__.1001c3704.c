// -[DLWDNSContext saveIp:domain:type:ttl:] @ 0x1001c3704
void __cdecl -[DLWDNSContext saveIp:domain:type:ttl:](
        DLWDNSContext *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5,
        unsigned int a6)
{
  int v7; // w22
  id v10; // x19
  id v11; // x0
  void *v12; // x21
  double v13; // d9
  unsigned int v14; // w8
  char *v15; // x0
  DLWRuleManager *v16; // x23
  double v17; // d0
  double v18; // d8
  __int64 v19; // x1
  id v20; // x23

  v7 = a5;
  v10 = objc_retain(a3);
  v11 = objc_retain(a4);
  v12 = v11;
  if ( v10 && v11 )
  {
    if ( a6 >= 0x3C )
    {
      if ( a6 >= 0x12C )
        v14 = 300;
      else
        v14 = a6;
      if ( a6 <= 0x258 )
        v13 = (double)v14;
      else
        v13 = 600.0;
    }
    else
    {
      v13 = 60.0;
    }
    if ( v7 != 1 && v7 != 28 )
    {
      v15 = (char *)objc_msgSend(objc_retainAutorelease(v10), "UTF8String");
      if ( v15 )
      {
        if ( strchr(v15, 58) )
          v7 = 28;
        else
          v7 = 1;
      }
      else
      {
        v7 = 1;
      }
    }
    v16 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    -[DLWRuleManager lowPowerDNSStaleTTLForDomain:](v16, "lowPowerDNSStaleTTLForDomain:", v12);
    v18 = v17;
    objc_release(v16);
    os_unfair_lock_lock(&self->_lock);
    v20 = objc_retainAutoreleasedReturnValue(-[GCDLinkedMap objectForKey:](self->_cacheMap, "objectForKey:", v12));
    if ( !v20 )
    {
      v20 = (id)objc_opt_new(&OBJC_CLASS___DLWDNSResult, v19);
      -[GCDLinkedMap setObject:forKey:](self->_cacheMap, "setObject:forKey:", v20, v12);
    }
    if ( v7 == 28 )
      objc_msgSend(v20, "setIp6:", v10);
    else
      objc_msgSend(v20, "setIp4:", v10);
    objc_msgSend(v20, "setExpire:", v13 + CFAbsoluteTimeGetCurrent());
    objc_msgSend(v20, "setStaleTTL:", v18);
    os_unfair_lock_unlock(&self->_lock);
    objc_release(v20);
  }
  objc_release(v12);
  objc_release(v10);
}
