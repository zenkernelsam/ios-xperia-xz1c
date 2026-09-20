// -[NEPacketTunnelNetworkSettings setupIPSettings] @ 0x1001dae4c size=0xa5c
void __cdecl -[NEPacketTunnelNetworkSettings setupIPSettings](NEPacketTunnelNetworkSettings *self, SEL a2)
{
  DLWRuleManager *v3; // x20
  id v4; // x19
  id v5; // x20
  DLWRuleManager *v6; // x23
  id v7; // x19
  void *v8; // x24
  void *v9; // x25
  DLWRuleManager *v10; // x24
  unsigned __int64 v11; // x25
  id v12; // x24
  unsigned int v13; // w26
  __int64 v14; // x19
  DLWLogger *v15; // x24
  NEIPv4Route *v16; // x24
  int i; // w28
  NSString *v18; // x25
  id v19; // x26
  void *v20; // x27
  unsigned int *v21; // x24
  id v22; // x25
  id v23; // x26
  id v24; // x27
  void *v25; // x24
  id v26; // x25
  void *v27; // x22
  void *v28; // x23
  DLWRuleManager *v29; // x26
  unsigned int v30; // w27
  id v31; // x25
  void *v32; // x26
  id v33; // x27
  NSNumber *v34; // x28
  void *v35; // x27
  id v36; // x25
  unsigned int v37; // w26
  id v38; // x25
  id v39; // x26
  void *v40; // x25
  void *v41; // x25
  void *v42; // x26
  DLWInterfaceManager *v43; // x25
  unsigned int v44; // w26
  NEIPv6Route *v45; // x25
  void *v46; // x0
  id v47; // x25
  NSNumber *v48; // x26
  void *v49; // x25
  DLWLogger *v50; // x25
  id v51; // x25
  id v52; // x26
  NSArray *v53; // x27
  NSArray *v54; // x28
  void *v55; // x25
  void *v56; // x25
  NEIPv4Settings *v57; // x26
  void *v58; // x25
  NEIPv4Settings *v59; // x26
  DLWRuleManager *v60; // x26
  NSString *v61; // x25
  DLWLogger *v62; // x26
  void *v63; // x19
  DLWInterfaceManager *v64; // x26
  unsigned int v65; // w27
  void *v66; // x24
  id v67; // x26
  id v68; // x27
  NSNumber *v69; // x28
  void *v70; // x26
  __int64 v71; // x26
  void *v72; // x26
  unsigned __int8 v73; // w27
  id v74; // x27
  NSArray *v75; // x28
  NSNumber *v76; // x26
  NSArray *v77; // x19
  void *v78; // x27
  void *v79; // x19
  NEIPv6Settings *v80; // x26
  void *v81; // x19
  NEIPv6Settings *v82; // x21
  void *v83; // [xsp+8h] [xbp-98h]
  id v84; // [xsp+10h] [xbp-90h]
  void *v85; // [xsp+18h] [xbp-88h]
  void *v86; // [xsp+20h] [xbp-80h]
  NSNumber *v87; // [xsp+28h] [xbp-78h] BYREF
  const __CFString *v88; // [xsp+30h] [xbp-70h] BYREF
  const __CFString *v89; // [xsp+38h] [xbp-68h] BYREF
  id v90; // [xsp+40h] [xbp-60h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager tunIncludedRoutes](v3, "tunIncludedRoutes"));
  objc_release(v3);
  v86 = v4;
  v5 = objc_retainAutoreleasedReturnValue(-[NEPacketTunnelNetworkSettings parseTunRoutes:included:](self, "parseTunRoutes:included:", v4, 1));
  v6 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager tunExcludedRoutes](v6, "tunExcludedRoutes"));
  objc_release(v6);
  v85 = v7;
  v84 = objc_retainAutoreleasedReturnValue(-[NEPacketTunnelNetworkSettings parseTunRoutes:included:](self, "parseTunRoutes:included:", v7, 0));
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "IPv4Routes"));
  v9 = objc_msgSend(v8, "count");
  objc_release(v8);
  if ( !v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v11 = -[DLWRuleManager compatibilityMode](v10, "compatibilityMode");
    objc_release(v10);
    v12 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v13 = (unsigned int)objc_msgSend(v12, "boolForKey:", CFSTR("group.com.liguangming.CompatibilityMode"));
    objc_release(v12);
    if ( v13 )
      v14 = 5;
    else
      v14 = v11;
    if ( byte_100804E10 == 1 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v15, "log:format:", 3, CFSTR("tunnel network proxy compatibility mode => %lu"), v14);
      objc_release(v15);
    }
    if ( v14 != 5 )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[NEIPv4Route defaultRoute](&OBJC_CLASS___NEIPv4Route, "defaultRoute"));
      objc_msgSend(v5, "addObject:", v16);
      objc_release(v16);
    }
    for ( i = 0; i != 8; ++i )
    {
      v18 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("%u.0.0.0"),
                (unsigned int)(1 << i)));
      v19 = objc_retainAutoreleasedReturnValue(
              -[NEPacketTunnelNetworkSettings subnetMaskWithLength:](
                self,
                "subnetMaskWithLength:",
                (unsigned __int8)(8 - i)));
      v20 = objc_msgSend(
              objc_alloc((Class)&OBJC_CLASS___NEIPv4Route),
              "initWithDestinationAddress:subnetMask:",
              v18,
              v19);
      objc_msgSend(v5, "addObject:", v20);
      objc_release(v20);
      objc_release(v19);
      objc_release(v18);
    }
  }
  v21 = (unsigned int *)sub_100045F34();
  v22 = objc_alloc((Class)&OBJC_CLASS___NEIPv4Route);
  v23 = objc_retainAutoreleasedReturnValue((id)sub_1000460B0(*v21));
  v24 = objc_retainAutoreleasedReturnValue(
          -[NEPacketTunnelNetworkSettings subnetMaskWithLength:](
            self,
            "subnetMaskWithLength:",
            *((unsigned __int8 *)v21 + 32)));
  v25 = objc_msgSend(v22, "initWithDestinationAddress:subnetMask:", v23, v24);
  objc_release(v24);
  objc_release(v23);
  objc_msgSend(v5, "addObject:", v25);
  v26 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  if ( (unsigned int)objc_msgSend(v26, "boolForKey:", CFSTR("group.com.liguangming.VPNIconHideEnabled")) )
  {
    objc_release(v26);
    v27 = v86;
    v28 = v84;
  }
  else
  {
    v29 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v30 = -[DLWRuleManager hideVpnIcon](v29, "hideVpnIcon");
    objc_release(v29);
    objc_release(v26);
    v27 = v86;
    v28 = v84;
    if ( !v30 )
      goto LABEL_15;
  }
  v31 = objc_retainAutoreleasedReturnValue(-[NEPacketTunnelNetworkSettings subnetMaskWithLength:](self, "subnetMaskWithLength:", 31));
  v32 = objc_msgSend(
          objc_alloc((Class)&OBJC_CLASS___NEIPv4Route),
          "initWithDestinationAddress:subnetMask:",
          CFSTR("0.0.0.0"),
          v31);
  objc_msgSend(v28, "addObject:", v32);
  v33 = objc_alloc((Class)&OBJC_CLASS___NEIPv6Route);
  v34 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 31));
  v35 = objc_msgSend(v33, "initWithDestinationAddress:networkPrefixLength:", CFSTR("::ffff:0.0.0.0"), v34);
  objc_release(v34);
  objc_msgSend(v28, "addObject:", v35);
  objc_release(v35);
  objc_release(v32);
  objc_release(v31);
LABEL_15:
  v36 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v37 = (unsigned int)objc_msgSend(v36, "boolForKey:", CFSTR("group.com.liguangming.SideStoreCompatibility"));
  objc_release(v36);
  if ( v37 )
  {
    v38 = objc_alloc((Class)&OBJC_CLASS___NEIPv4Route);
    v39 = objc_retainAutoreleasedReturnValue(-[NEPacketTunnelNetworkSettings subnetMaskWithLength:](self, "subnetMaskWithLength:", 32));
    v40 = objc_msgSend(v38, "initWithDestinationAddress:subnetMask:", CFSTR("10.7.0.1"), v39);
    objc_release(v39);
    objc_msgSend(v5, "addObject:", v40);
    objc_release(v40);
  }
  v41 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "IPv6Routes"));
  v42 = objc_msgSend(v41, "count");
  objc_release(v41);
  if ( !v42 )
  {
    v43 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
    v44 = -[DLWInterfaceManager supportsIPv6](v43, "supportsIPv6");
    objc_release(v43);
    v45 = objc_retainAutoreleasedReturnValue(+[NEIPv6Route defaultRoute](&OBJC_CLASS___NEIPv6Route, "defaultRoute"));
    if ( v44 )
      v46 = v5;
    else
      v46 = v28;
    objc_msgSend(v46, "addObject:", v45);
    objc_release(v45);
  }
  v47 = objc_alloc((Class)&OBJC_CLASS___NEIPv6Route);
  v48 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 104));
  v49 = objc_msgSend(
          v47,
          "initWithDestinationAddress:networkPrefixLength:",
          CFSTR("5368:6164:6f77:726f:636b:6574:f000:0"),
          v48);
  objc_release(v48);
  objc_msgSend(v5, "addObject:", v49);
  objc_release(v49);
  if ( byte_100804E10 == 1 )
  {
    v50 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v50, "log:format:", 2, CFSTR("tunnel network setup ipv4 settings"));
    objc_release(v50);
  }
  v51 = objc_alloc((Class)&OBJC_CLASS___NEIPv4Settings);
  v52 = objc_retainAutoreleasedReturnValue((id)sub_1000461BC());
  v90 = v52;
  v53 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v90, 1));
  v89 = CFSTR("255.255.255.0");
  v54 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v89, 1));
  v55 = objc_msgSend(v51, "initWithAddresses:subnetMasks:", v53, v54);
  -[NEPacketTunnelNetworkSettings setIPv4Settings:](self, "setIPv4Settings:", v55);
  objc_release(v55);
  objc_release(v54);
  objc_release(v53);
  objc_release(v52);
  v56 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "IPv4Routes"));
  v57 = objc_retainAutoreleasedReturnValue(-[NEPacketTunnelNetworkSettings IPv4Settings](self, "IPv4Settings"));
  -[NEIPv4Settings setIncludedRoutes:](v57, "setIncludedRoutes:", v56);
  objc_release(v57);
  objc_release(v56);
  v58 = objc_retainAutoreleasedReturnValue(objc_msgSend(v28, "IPv4Routes"));
  v59 = objc_retainAutoreleasedReturnValue(-[NEPacketTunnelNetworkSettings IPv4Settings](self, "IPv4Settings"));
  -[NEIPv4Settings setExcludedRoutes:](v59, "setExcludedRoutes:", v58);
  objc_release(v59);
  objc_release(v58);
  v60 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v61 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager IPv6VIF](v60, "IPv6VIF"));
  objc_release(v60);
  if ( byte_100804E10 == 1 )
  {
    v62 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v62, "log:format:", 2, CFSTR("tunnel network setup ipv6 settings => %@"), v61);
    objc_release(v62);
  }
  if ( !-[NSString isEqualToString:](v61, "isEqualToString:", CFSTR("off")) )
  {
    v64 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
    v65 = -[DLWInterfaceManager supportsIPv6](v64, "supportsIPv6");
    objc_release(v64);
    v83 = v25;
    if ( v65 )
    {
      v66 = v27;
      v67 = objc_alloc((Class)&OBJC_CLASS___NEIPv6Route);
      v68 = objc_retainAutoreleasedReturnValue((id)sub_1000461EC());
      v69 = objc_retainAutoreleasedReturnValue(
              +[NSNumber numberWithInt:](
                &OBJC_CLASS___NSNumber,
                "numberWithInt:",
                (unsigned int)*(unsigned __int8 *)(sub_100045F34() + 32) + 96));
      v70 = objc_msgSend(v67, "initWithDestinationAddress:networkPrefixLength:", v68, v69);
      objc_release(v69);
      objc_release(v68);
      objc_msgSend(v5, "addObject:", v70);
      objc_release(v70);
      v71 = 64;
    }
    else
    {
      v72 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "IPv6Routes"));
      v66 = v27;
      if ( (unsigned __int64)objc_msgSend(v72, "count") <= 1 )
      {
        v73 = -[NSString isEqualToString:](v61, "isEqualToString:", CFSTR("always"));
        objc_release(v72);
        if ( (v73 & 1) == 0 )
        {
          v71 = 128;
          goto LABEL_35;
        }
      }
      else
      {
        objc_release(v72);
      }
      v71 = 64;
    }
LABEL_35:
    v74 = objc_alloc((Class)&OBJC_CLASS___NEIPv6Settings);
    v88 = CFSTR("fd00:1234:ffff::10");
    v75 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v88, 1));
    v76 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedChar:](&OBJC_CLASS___NSNumber, "numberWithUnsignedChar:", v71));
    v87 = v76;
    v77 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v87, 1));
    v78 = objc_msgSend(v74, "initWithAddresses:networkPrefixLengths:", v75, v77);
    -[NEPacketTunnelNetworkSettings setIPv6Settings:](self, "setIPv6Settings:", v78);
    objc_release(v78);
    objc_release(v77);
    objc_release(v76);
    objc_release(v75);
    v79 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "IPv6Routes"));
    v80 = objc_retainAutoreleasedReturnValue(-[NEPacketTunnelNetworkSettings IPv6Settings](self, "IPv6Settings"));
    -[NEIPv6Settings setIncludedRoutes:](v80, "setIncludedRoutes:", v79);
    objc_release(v80);
    objc_release(v79);
    v81 = objc_retainAutoreleasedReturnValue(objc_msgSend(v28, "IPv6Routes"));
    v82 = objc_retainAutoreleasedReturnValue(-[NEPacketTunnelNetworkSettings IPv6Settings](self, "IPv6Settings"));
    -[NEIPv6Settings setExcludedRoutes:](v82, "setExcludedRoutes:", v81);
    objc_release(v82);
    objc_release(v81);
    v63 = v85;
    v27 = v66;
    v25 = v83;
    goto LABEL_36;
  }
  -[NEPacketTunnelNetworkSettings setIPv6Settings:](self, "setIPv6Settings:", 0);
  v63 = v85;
LABEL_36:
  objc_release(v61);
  objc_release(v25);
  objc_release(v28);
  objc_release(v63);
  objc_release(v5);
  objc_release(v27);
}