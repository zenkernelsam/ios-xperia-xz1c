// -[DLWTailscaleSocket finishDNSQuery:withMagicDNSRecord:] @ 0x100138fd8
bool __cdecl -[DLWTailscaleSocket finishDNSQuery:withMagicDNSRecord:](DLWTailscaleSocket *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x0
  void *v7; // x20
  bool v8; // w21
  void *v9; // x21
  void *v10; // x22
  void *v11; // x23
  void *v12; // x21
  __int64 v13; // x1
  void *v14; // x21
  CFAbsoluteTime v15; // d8
  void *v16; // x21
  void *v17; // x22
  void *v18; // x23
  __int64 v19; // x4
  void *v20; // x22
  void *v21; // x23
  __int64 v22; // x4

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  v7 = v6;
  v8 = 0;
  if ( v5 && v6 )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "ip4"));
    if ( objc_msgSend(v9, "length") )
    {
      objc_release(v9);
    }
    else
    {
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "ip6"));
      v11 = objc_msgSend(v10, "length");
      objc_release(v10);
      objc_release(v9);
      if ( !v11 )
      {
        v8 = 0;
        goto LABEL_15;
      }
    }
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "dnsResult"));
    objc_release(v12);
    if ( !v12 )
    {
      v14 = (void *)objc_opt_new(&OBJC_CLASS___DLWDNSResult, v13);
      objc_msgSend(v5, "setDnsResult:", v14);
      objc_release(v14);
    }
    v15 = CFAbsoluteTimeGetCurrent() + 60.0;
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "dnsResult"));
    objc_msgSend(v16, "setExpire:", v15);
    objc_release(v16);
    objc_msgSend(v5, "setCount:", 2);
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "ip4"));
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "ip4"));
    if ( v18 )
      v19 = 1;
    else
      v19 = 8;
    v8 = 1;
    objc_msgSend(v5, "processWithIp:type:state:", v17, 1, v19);
    objc_release(v18);
    objc_release(v17);
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "ip6"));
    v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "ip6"));
    if ( v21 )
      v22 = 1;
    else
      v22 = 8;
    objc_msgSend(v5, "processWithIp:type:state:", v20, 28, v22);
    objc_release(v21);
    objc_release(v20);
  }
LABEL_15:
  objc_release(v7);
  objc_release(v5);
  return v8;
}
