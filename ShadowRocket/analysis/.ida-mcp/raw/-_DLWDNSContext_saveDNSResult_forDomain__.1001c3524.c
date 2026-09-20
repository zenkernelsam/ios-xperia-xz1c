// -[DLWDNSContext saveDNSResult:forDomain:] @ 0x1001c3524
void __cdecl -[DLWDNSContext saveDNSResult:forDomain:](DLWDNSContext *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x0
  void *v8; // x21
  double v9; // d0
  double v10; // d8
  DLWRuleManager *v11; // x22
  double v12; // d0
  id v13; // x22
  void *v14; // x23
  void *v15; // x23
  void *v16; // x23
  void *v17; // x23
  void *v18; // x23
  void *v19; // x23

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = v7;
  if ( v6 && v7 )
  {
    objc_msgSend(v6, "staleTTL");
    v10 = v9;
    if ( v9 <= 0.0 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      -[DLWRuleManager lowPowerDNSStaleTTLForDomain:](v11, "lowPowerDNSStaleTTLForDomain:", v8);
      v10 = v12;
      objc_release(v11);
    }
    os_unfair_lock_lock(&self->_lock);
    v13 = objc_retainAutoreleasedReturnValue(-[GCDLinkedMap objectForKey:](self->_cacheMap, "objectForKey:", v8));
    if ( v13 )
    {
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "ech"));
      objc_release(v14);
      if ( v14 )
      {
        v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "ech"));
        objc_msgSend(v13, "setEch:", v15);
        objc_release(v15);
      }
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "ip4"));
      objc_release(v16);
      if ( v16 )
      {
        v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "ip4"));
        objc_msgSend(v13, "setIp4:", v17);
        objc_release(v17);
      }
      v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "ip6"));
      objc_release(v18);
      if ( v18 )
      {
        v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "ip6"));
        objc_msgSend(v13, "setIp6:", v19);
        objc_release(v19);
      }
      objc_msgSend(v6, "expire");
      objc_msgSend(v13, "setExpire:");
      objc_msgSend(v13, "setStaleTTL:", v10);
    }
    else
    {
      objc_msgSend(v6, "setStaleTTL:", v10);
      -[GCDLinkedMap setObject:forKey:](self->_cacheMap, "setObject:forKey:", v6, v8);
    }
    os_unfair_lock_unlock(&self->_lock);
    objc_release(v13);
  }
  objc_release(v8);
  objc_release(v6);
}
