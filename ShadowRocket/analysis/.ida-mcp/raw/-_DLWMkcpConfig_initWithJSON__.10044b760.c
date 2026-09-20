// -[DLWMkcpConfig initWithJSON:] @ 0x10044b760
DLWMkcpConfig *__cdecl -[DLWMkcpConfig initWithJSON:](DLWMkcpConfig *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMkcpConfig *v5; // x20
  void *v6; // x21
  void *v7; // x21
  void *v8; // x21
  void *v9; // x21
  void *v10; // x21
  void *v11; // x21
  void *v12; // x21
  void *v13; // x21
  void *v14; // x21
  void *v15; // x21
  const __CFString *v16; // x0
  __CFString *v17; // x22
  const __CFString *v18; // x2
  DLWMkcpObfs *v19; // x21
  void *v20; // x21
  DLWMkcpCrypt *v21; // x0
  DLWMkcpCrypt *v22; // x22
  DLWMkcpCrypt *v23; // x21
  DLWMkcpCrypt *v24; // x22

  v4 = objc_retain(a3);
  v5 = -[DLWMkcpConfig init](self, "init");
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("mtu")));
    objc_release(v6);
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("mtu")));
      -[DLWMkcpConfig setMtu:](v5, "setMtu:", objc_msgSend(v7, "intValue"));
      objc_release(v7);
    }
    if ( -[DLWMkcpConfig mtu](v5, "mtu") < 0x240 || -[DLWMkcpConfig mtu](v5, "mtu") >= 0x5B5 )
      -[DLWMkcpConfig setMtu:](v5, "setMtu:", 1350);
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("tti")));
    objc_release(v8);
    if ( v8 )
    {
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("tti")));
      -[DLWMkcpConfig setTti:](v5, "setTti:", objc_msgSend(v9, "intValue"));
      objc_release(v9);
    }
    if ( -[DLWMkcpConfig tti](v5, "tti") < 0xA || -[DLWMkcpConfig tti](v5, "tti") >= 0x65 )
      -[DLWMkcpConfig setTti:](v5, "setTti:", 50);
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("uplinkCapacity")));
    objc_release(v10);
    if ( v10 )
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("uplinkCapacity")));
      -[DLWMkcpConfig setUplinkCapacity:](v5, "setUplinkCapacity:", objc_msgSend(v11, "intValue"));
      objc_release(v11);
    }
    if ( !-[DLWMkcpConfig uplinkCapacity](v5, "uplinkCapacity") )
      -[DLWMkcpConfig setUplinkCapacity:](v5, "setUplinkCapacity:", 5);
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("downlinkCapacity")));
    objc_release(v12);
    if ( v12 )
    {
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("downlinkCapacity")));
      -[DLWMkcpConfig setDownlinkCapacity:](v5, "setDownlinkCapacity:", objc_msgSend(v13, "intValue"));
      objc_release(v13);
    }
    if ( -[DLWMkcpConfig downlinkCapacity](v5, "downlinkCapacity") )
      -[DLWMkcpConfig setDownlinkCapacity:](v5, "setDownlinkCapacity:", 20);
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("congestion")));
    objc_release(v14);
    if ( v14 )
    {
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("congestion")));
      -[DLWMkcpConfig setCongestion:](v5, "setCongestion:", objc_msgSend(v15, "boolValue"));
      objc_release(v15);
    }
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("header")));
    v17 = (__CFString *)v16;
    if ( v16 )
      v18 = v16;
    else
      v18 = CFSTR("none");
    v19 = objc_retainAutoreleasedReturnValue(+[DLWMkcpObfs obfsWithName:config:](&OBJC_CLASS___DLWMkcpObfs, "obfsWithName:config:", v18, v4));
    -[DLWMkcpConfig setObfs:](v5, "setObfs:", v19);
    objc_release(v19);
    objc_release(v17);
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("seed")));
    objc_release(v20);
    v21 = objc_alloc(&OBJC_CLASS___DLWMkcpCrypt);
    v22 = v21;
    if ( v20 )
    {
      v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("seed")));
      v24 = -[DLWMkcpCrypt initWithSeed:](v22, "initWithSeed:", v23);
      -[DLWMkcpConfig setSecurity:](v5, "setSecurity:", v24);
      objc_release(v24);
    }
    else
    {
      v23 = -[DLWMkcpCrypt init](v21, "init");
      -[DLWMkcpConfig setSecurity:](v5, "setSecurity:", v23);
    }
    objc_release(v23);
  }
  objc_release(v4);
  return v5;
}
