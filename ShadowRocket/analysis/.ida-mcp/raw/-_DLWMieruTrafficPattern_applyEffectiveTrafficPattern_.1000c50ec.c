// -[DLWMieruTrafficPattern applyEffectiveTrafficPattern] @ 0x1000c50ec
void __cdecl -[DLWMieruTrafficPattern applyEffectiveTrafficPattern](DLWMieruTrafficPattern *self, SEL a2)
{
  __int64 v3; // x20
  NSProcessInfo *v4; // x20
  __CFString *v5; // x0
  __CFString *v6; // x21
  __CFString *v7; // x22
  unsigned int v8; // w22
  NSString *v9; // x21
  NSString *v10; // x21
  NSString *v11; // x21
  __int64 v12; // x2
  NSString *v13; // x21
  NSString *v14; // x21
  __int64 v15; // x2
  unsigned __int64 v16; // x0
  int v17; // w8
  int v18; // w21
  unsigned __int64 v19; // x22
  NSString *v20; // x20

  if ( -[DLWMieruTrafficPattern seedSet](self, "seedSet") )
  {
    v3 = -[DLWMieruTrafficPattern seed](self, "seed");
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSProcessInfo processInfo](&OBJC_CLASS___NSProcessInfo, "processInfo"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSProcessInfo hostName](v4, "hostName"));
    v6 = v5;
    if ( !v5 )
      v5 = &stru_100735290;
    v7 = objc_retain(v5);
    objc_release(v6);
    objc_release(v4);
    v3 = sub_1000C5494(0x7FFFFFFF, v7);
    objc_release(v7);
  }
  if ( -[DLWMieruTrafficPattern unlockAllSet](self, "unlockAllSet") )
    v8 = !-[DLWMieruTrafficPattern unlockAll](self, "unlockAll");
  else
    v8 = 1;
  if ( !-[DLWMieruTrafficPattern tcpFragmentSet](self, "tcpFragmentSet")
    || !-[DLWMieruTrafficPattern tcpFragmentEnableSet](self, "tcpFragmentEnableSet") )
  {
    if ( v8 )
    {
      -[DLWMieruTrafficPattern setTcpFragmentEnabled:](self, "setTcpFragmentEnabled:", 0);
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(
             +[NSString stringWithFormat:](
               &OBJC_CLASS___NSString,
               "stringWithFormat:",
               CFSTR("%ld:tcpFragment.enable"),
               v3));
      -[DLWMieruTrafficPattern setTcpFragmentEnabled:](self, "setTcpFragmentEnabled:", sub_1000C5494(2, v9) == 1);
      objc_release(v9);
    }
  }
  if ( !-[DLWMieruTrafficPattern tcpFragmentSet](self, "tcpFragmentSet")
    || !-[DLWMieruTrafficPattern tcpFragmentMaxSleepMSSet](self, "tcpFragmentMaxSleepMSSet") )
  {
    if ( v8 )
    {
      -[DLWMieruTrafficPattern setTcpFragmentMaxSleepMS:](self, "setTcpFragmentMaxSleepMS:", 0);
    }
    else
    {
      v10 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("%ld:tcpFragment.maxSleepMs"),
                v3));
      -[DLWMieruTrafficPattern setTcpFragmentMaxSleepMS:](
        self,
        "setTcpFragmentMaxSleepMS:",
        sub_1000C5494(100, v10) + 1);
      objc_release(v10);
    }
  }
  if ( !-[DLWMieruTrafficPattern nonceSet](self, "nonceSet")
    || !-[DLWMieruTrafficPattern nonceTypeSet](self, "nonceTypeSet") )
  {
    v11 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%ld:nonce.type"), v3));
    if ( (v8 & 1) != 0 )
      v12 = sub_1000C5494(2, v11) + 1;
    else
      v12 = sub_1000C5494(3, v11);
    -[DLWMieruTrafficPattern setNonceType:](self, "setNonceType:", v12);
    objc_release(v11);
  }
  if ( !-[DLWMieruTrafficPattern nonceSet](self, "nonceSet")
    || !-[DLWMieruTrafficPattern nonceApplyToAllUDPPacketsSet](self, "nonceApplyToAllUDPPacketsSet") )
  {
    v13 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("%ld:nonce.applyToAllUDPPacket"),
              v3));
    -[DLWMieruTrafficPattern setNonceApplyToAllUDPPackets:](
      self,
      "setNonceApplyToAllUDPPackets:",
      sub_1000C5494(2, v13) == 1);
    objc_release(v13);
  }
  if ( !-[DLWMieruTrafficPattern nonceSet](self, "nonceSet")
    || !-[DLWMieruTrafficPattern nonceMinLengthSet](self, "nonceMinLengthSet") )
  {
    v14 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%ld:nonce.minLen"), v3));
    if ( (v8 & 1) != 0 )
      v15 = sub_1000C5494(7, v14) + 6;
    else
      v15 = sub_1000C5494(13, v14);
    -[DLWMieruTrafficPattern setNonceMinLength:](self, "setNonceMinLength:", v15);
    objc_release(v14);
  }
  if ( !-[DLWMieruTrafficPattern nonceSet](self, "nonceSet")
    || !-[DLWMieruTrafficPattern nonceMaxLengthSet](self, "nonceMaxLengthSet") )
  {
    v16 = -[DLWMieruTrafficPattern nonceMinLength](self, "nonceMinLength");
    v17 = 12;
    if ( v16 < 0xC )
      v17 = v16;
    v18 = 13 - v17;
    v19 = -[DLWMieruTrafficPattern nonceMinLength](self, "nonceMinLength");
    v20 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%ld:nonce.maxLen"), v3));
    -[DLWMieruTrafficPattern setNonceMaxLength:](self, "setNonceMaxLength:", sub_1000C5494(v18, v20) + v19);
    objc_release(v20);
  }
}
