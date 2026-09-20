// -[DLWRuleManager parseGeneral] @ 0x10008be34
void __cdecl -[DLWRuleManager parseGeneral](DLWRuleManager *self, SEL a2)
{
  id v3; // x24
  void *v4; // x0
  void *v5; // x19
  DLWLogger *v6; // x22
  void *v7; // x22
  unsigned __int8 v8; // w0
  void *v9; // x19
  unsigned __int8 v10; // w0
  void *v11; // x22
  unsigned __int8 v12; // w0
  void *v13; // x19
  unsigned __int8 v14; // w0
  void *v15; // x22
  unsigned __int8 v16; // w0
  void *v17; // x19
  unsigned __int8 v18; // w0
  void *v19; // x22
  unsigned __int8 v20; // w0
  void *v21; // x23
  void *v22; // x19
  unsigned __int8 v23; // w0
  void *v24; // x22
  unsigned __int8 v25; // w0
  void *v26; // x19
  unsigned __int8 v27; // w0
  void *v28; // x22
  unsigned __int8 v29; // w0
  void *v30; // x19
  unsigned __int8 v31; // w0
  void *v32; // x23
  unsigned __int8 v33; // w0
  __CFString *v34; // x22
  unsigned __int8 v35; // w0
  void *v36; // x0
  void *v37; // x23
  __CFString *v38; // x19
  __CFString *v39; // x1
  void *v40; // x0
  void *v41; // x23
  __CFString *v42; // x22
  __CFString *v43; // x1
  __CFString *v44; // x19
  __CFString *v45; // x1
  __CFString *v46; // x22
  __CFString *v47; // x1
  __CFString *v48; // x19
  __CFString *v49; // x22
  __CFString *v50; // x22
  __CFString *v51; // x19
  void *v52; // x19
  unsigned __int8 v53; // w8
  void *v54; // x22
  unsigned __int8 v55; // w0
  void *v56; // x19
  unsigned __int8 v57; // w0
  void *v58; // x23
  unsigned __int8 v59; // w0
  void *v60; // x22
  __int64 v61; // x1
  unsigned __int8 v62; // w0
  DLWDomainTrie *lowPowerSystemDomainTrie; // x0
  DLWDomainTrie *v64; // x0
  DLWDomainTrie *v65; // x8
  DLWDomainTrie *v66; // x19
  NSNumber *v67; // x23
  DLWDomainTrie *v68; // x19
  NSNumber *v69; // x23
  id v70; // x19
  void *v71; // x0
  void *v72; // x23
  __int64 v73; // x21
  void *i; // x27
  __int64 v75; // x24
  DLWDomainTrie *v76; // x25
  NSNumber *v77; // x26
  DLWDomainTrie *v78; // x19
  __int64 v79; // x0
  DLWDomainTrie *v80; // x23
  void *v81; // x0
  void *v82; // x24
  __int64 v83; // x21
  void *j; // x28
  void *v85; // x25
  DLWDomainTrie *v86; // x26
  NSNumber *v87; // x27
  void *v88; // x25
  unsigned __int64 v89; // x8
  void *v90; // x0
  void *v91; // x19
  __int64 v92; // x0
  __int64 v93; // x1
  DLWDomainTrie *v94; // x0
  DLWDomainTrie *alwaysRealIPTrie; // x8
  id v96; // x19
  void *v97; // x0
  void *v98; // x22
  __int64 v99; // x20
  void *k; // x27
  __int64 v101; // x23
  DLWDomainTrie *v102; // x24
  NSNumber *v103; // x26
  DLWDomainTrie *v104; // x0
  void *v105; // x26
  __int64 v106; // x0
  __int64 v107; // x1
  DLWHijackDnsSet *hijackDnsSet; // x19
  id v109; // x22
  void *v110; // x0
  void *v111; // x23
  __int64 v112; // x20
  void *m; // x21
  DLWHijackDnsSet *v114; // x1
  void *v115; // x19
  NSArray *v116; // x0
  NSArray *DNSServers; // x8
  void *v118; // x19
  NSArray *v119; // x0
  NSArray *directDNSServers; // x8
  void *v121; // x19
  NSArray *v122; // x0
  NSArray *fallbackDNSServers; // x8
  void *v124; // x19
  NSArray *v125; // x0
  NSArray *proxyDNSServers; // x8
  void *v127; // x19
  NSString *udpPolicyNotSupportedBehaviour; // x19
  void *v129; // x0
  void *v130; // x19
  __int64 v131; // x1
  NSIndexSet *udpWhitelist; // x20
  void *v133; // x0
  void *v134; // x19
  __int64 v135; // x23
  const __CFString *v136; // x21
  void *v137; // x26
  void *v138; // x22
  __int64 v139; // x19
  NSIndexSet *v140; // x28
  const __CFString *v141; // x27
  void *v142; // x23
  void *v143; // x24
  void *v144; // x25
  unsigned __int16 v145; // w20
  void *v146; // x24
  void *v147; // x25
  unsigned __int16 v148; // w21
  __int64 v149; // x8
  NSIndexSet *v150; // x1
  void *v151; // x26
  DLWDomainTrie *httpHostsTrie; // x0
  NSArray *v153; // x20
  void *v154; // x19
  NSArray *v155; // x27
  void *v156; // x0
  void *v157; // x22
  __int64 v158; // x20
  void *n; // x21
  __int64 v160; // x23
  void *v161; // x28
  __int64 v162; // x0
  id v163; // [xsp+8h] [xbp-548h]
  id v164; // [xsp+10h] [xbp-540h]
  id v165; // [xsp+18h] [xbp-538h]
  id v166; // [xsp+20h] [xbp-530h]
  void *context; // [xsp+28h] [xbp-528h]
  void *v168; // [xsp+30h] [xbp-520h]
  void *v169; // [xsp+38h] [xbp-518h]
  id obj; // [xsp+40h] [xbp-510h]
  DLWRuleManager *v171; // [xsp+48h] [xbp-508h]
  __int128 v172; // [xsp+50h] [xbp-500h] BYREF
  __int128 v173; // [xsp+60h] [xbp-4F0h]
  __int128 v174; // [xsp+70h] [xbp-4E0h]
  __int128 v175; // [xsp+80h] [xbp-4D0h]
  __int128 v176; // [xsp+90h] [xbp-4C0h] BYREF
  __int128 v177; // [xsp+A0h] [xbp-4B0h]
  __int128 v178; // [xsp+B0h] [xbp-4A0h]
  __int128 v179; // [xsp+C0h] [xbp-490h]
  __int128 v180; // [xsp+D0h] [xbp-480h] BYREF
  __int128 v181; // [xsp+E0h] [xbp-470h]
  __int128 v182; // [xsp+F0h] [xbp-460h]
  __int128 v183; // [xsp+100h] [xbp-450h]
  __int128 v184; // [xsp+110h] [xbp-440h] BYREF
  __int128 v185; // [xsp+120h] [xbp-430h]
  __int128 v186; // [xsp+130h] [xbp-420h]
  __int128 v187; // [xsp+140h] [xbp-410h]
  __int128 v188; // [xsp+150h] [xbp-400h] BYREF
  __int128 v189; // [xsp+160h] [xbp-3F0h]
  __int128 v190; // [xsp+170h] [xbp-3E0h]
  __int128 v191; // [xsp+180h] [xbp-3D0h]
  __int128 v192; // [xsp+190h] [xbp-3C0h] BYREF
  __int128 v193; // [xsp+1A0h] [xbp-3B0h]
  __int128 v194; // [xsp+1B0h] [xbp-3A0h]
  __int128 v195; // [xsp+1C0h] [xbp-390h]
  _BYTE v196[128]; // [xsp+1D0h] [xbp-380h] BYREF
  _QWORD v197[4]; // [xsp+250h] [xbp-300h] BYREF
  _BYTE v198[128]; // [xsp+270h] [xbp-2E0h] BYREF
  _BYTE v199[128]; // [xsp+2F0h] [xbp-260h] BYREF
  _BYTE v200[128]; // [xsp+370h] [xbp-1E0h] BYREF
  _BYTE v201[128]; // [xsp+3F0h] [xbp-160h] BYREF
  _BYTE v202[128]; // [xsp+470h] [xbp-E0h] BYREF

  context = objc_autoreleasePoolPush();
  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("general")));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("ipv6")));
  v5 = v4;
  if ( v4 )
    LOBYTE(v4) = (unsigned __int8)objc_msgSend(v4, "isEqualToString:", CFSTR("true"));
  self->_isIPv6Enable = (char)v4;
  if ( byte_100804E10 == 1 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v6, "log:format:", 3, CFSTR("rule manager user config ipv6 = %d"), self->_isIPv6Enable);
    objc_release(v6);
  }
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("prefer-ipv6")));
  objc_release(v5);
  if ( v7 )
    v8 = (unsigned __int8)objc_msgSend(v7, "isEqualToString:", CFSTR("true"));
  else
    v8 = 0;
  self->_preferIPv6 = v8;
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("ipv6-only-if-no-ipv4-dns")));
  objc_release(v7);
  if ( v9 )
    v10 = (unsigned __int8)objc_msgSend(v9, "isEqualToString:", CFSTR("true"));
  else
    v10 = 0;
  self->_allowIPv6Only = v10;
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("dns-direct-system")));
  objc_release(v9);
  if ( v11 )
    v12 = (unsigned __int8)objc_msgSend(v11, "isEqualToString:", CFSTR("true"));
  else
    v12 = 0;
  self->_isDNSDirectSystem = v12;
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("icmp-auto-reply")));
  objc_release(v11);
  if ( v13 )
    v14 = (unsigned __int8)objc_msgSend(v13, "isEqualToString:", CFSTR("true"));
  else
    v14 = 1;
  self->_icmpAutoReply = v14;
  v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("private-ip-answer")));
  objc_release(v13);
  if ( v15 )
    v16 = (unsigned __int8)objc_msgSend(v15, "isEqualToString:", CFSTR("true"));
  else
    v16 = 1;
  self->_allowPrivateIp = v16;
  v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("always-reject-url-rewrite")));
  objc_release(v15);
  if ( v17 )
    v18 = (unsigned __int8)objc_msgSend(v17, "isEqualToString:", CFSTR("true"));
  else
    v18 = 0;
  self->_alwaysRejectUrlRewrite = v18;
  v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("skip-http-host-port")));
  objc_release(v17);
  if ( v19 )
    v20 = (unsigned __int8)objc_msgSend(v19, "isEqualToString:", CFSTR("true"));
  else
    v20 = 1;
  self->_skipHTTPHostPort = v20;
  v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("dns-direct-fallback-proxy")));
  objc_release(v19);
  self->_dnsDirectFallbackProxy = (unsigned __int8)objc_msgSend(v21, "isEqualToString:", CFSTR("true"));
  v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("exclude-simple-hostnames")));
  objc_release(v21);
  if ( v22 )
    v23 = (unsigned __int8)objc_msgSend(v22, "isEqualToString:", CFSTR("true"));
  else
    v23 = 1;
  self->_excludeSimpleHostnames = v23;
  v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("rewrite-enable")));
  objc_release(v22);
  if ( v24 )
    v25 = (unsigned __int8)objc_msgSend(v24, "isEqualToString:", CFSTR("true"));
  else
    v25 = 1;
  self->_rewriteEnable = v25;
  v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("scripting-enable")));
  objc_release(v24);
  if ( v26 )
    v27 = (unsigned __int8)objc_msgSend(v26, "isEqualToString:", CFSTR("true"));
  else
    v27 = 1;
  self->_scriptingEnable = v27;
  v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("always-ip-address")));
  objc_release(v26);
  if ( v28 )
    v29 = (unsigned __int8)objc_msgSend(v28, "isEqualToString:", CFSTR("true"));
  else
    v29 = 0;
  self->_alwaysIPAddress = v29;
  v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("allow-dns-svcb")));
  objc_release(v28);
  if ( v30 )
    v31 = (unsigned __int8)objc_msgSend(v30, "isEqualToString:", CFSTR("true"));
  else
    v31 = 0;
  self->_allowDNSSvcb = v31;
  v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("allow-dns-all")));
  objc_release(v30);
  if ( v32 )
    v33 = (unsigned __int8)objc_msgSend(v32, "isEqualToString:", CFSTR("true"));
  else
    v33 = 1;
  self->_allowDNSAll = v33;
  v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("allow-dns-probe")));
  objc_release(v32);
  if ( v34 )
    v35 = (unsigned __int8)-[__CFString isEqualToString:](v34, "isEqualToString:", CFSTR("true"));
  else
    v35 = 0;
  self->_allowDNSProbe = v35;
  v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("stun-response-ip")));
  v37 = v36;
  if ( v36 )
  {
    v38 = objc_retain(v36);
  }
  else
  {
    v38 = objc_retain(objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("stun-response-ip-if-reject"))));
    objc_release(v34);
    v34 = v38;
  }
  objc_release(v34);
  objc_release(v37);
  if ( -[__CFString length](v38, "length") )
    v39 = v38;
  else
    v39 = &stru_100735290;
  objc_storeStrong((id *)&self->_stunResponseIp, v39);
  v40 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("stun-response-ipv6")));
  v41 = v40;
  if ( v40 )
  {
    v42 = objc_retain(v40);
  }
  else
  {
    v42 = objc_retain(objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("stun-response-ipv6-if-reject"))));
    objc_release(v38);
    v38 = v42;
  }
  objc_release(v38);
  objc_release(v41);
  if ( -[__CFString length](v42, "length") )
    v43 = v42;
  else
    v43 = &stru_100735290;
  objc_storeStrong((id *)&self->_stunResponseIpv6, v43);
  v44 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("proxy-test-url")));
  objc_release(v42);
  if ( v44 )
    v45 = v44;
  else
    v45 = &stru_100735290;
  objc_storeStrong((id *)&self->_proxyTestUrl, v45);
  v46 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("proxy-test-udp")));
  objc_release(v44);
  if ( v46 )
    v47 = v46;
  else
    v47 = &stru_100735290;
  objc_storeStrong((id *)&self->_proxyTestUdp, v47);
  v48 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("ipv6-pober-server")));
  objc_release(v46);
  v49 = CFSTR("gateway.icloud.com");
  if ( v48 && -[__CFString length](v48, "length") )
    v49 = v48;
  objc_storeStrong((id *)&self->_IPv6PoberServer, v49);
  v50 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("ipv6-vif")));
  objc_release(v48);
  v51 = CFSTR("auto");
  if ( v50 && -[__CFString length](v50, "length") )
    v51 = v50;
  objc_storeStrong((id *)&self->_IPv6VIF, v51);
  v52 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("block-quic")));
  objc_release(v50);
  if ( v52 )
  {
    if ( (unsigned int)objc_msgSend(v52, "isEqualToString:", CFSTR("all-proxy")) )
    {
      v53 = 1;
LABEL_78:
      self->_quicBlockingPolicy = v53;
      goto LABEL_80;
    }
    if ( (unsigned int)objc_msgSend(v52, "isEqualToString:", CFSTR("all")) )
    {
      v53 = 2;
      goto LABEL_78;
    }
    if ( (unsigned int)objc_msgSend(v52, "isEqualToString:", CFSTR("always-allow")) )
    {
      v53 = 3;
      goto LABEL_78;
    }
  }
  self->_quicBlockingPolicy = 0;
LABEL_80:
  v54 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("hide-vpn-icon")));
  objc_release(v52);
  if ( v54 )
    v55 = (unsigned __int8)objc_msgSend(v54, "isEqualToString:", CFSTR("true"));
  else
    v55 = 0;
  self->_hideVpnIcon = v55;
  v56 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("close-if-proxy-chain-missing")));
  objc_release(v54);
  if ( v56 )
    v57 = (unsigned __int8)objc_msgSend(v56, "isEqualToString:", CFSTR("true"));
  else
    v57 = 0;
  self->_closeIfProxyChainMissing = v57;
  v58 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("use-local-host-item-for-proxy")));
  objc_release(v56);
  if ( v58 )
    v59 = (unsigned __int8)objc_msgSend(v58, "isEqualToString:", CFSTR("true"));
  else
    v59 = 0;
  self->_useLocalHostItemForProxy = v59;
  v60 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("system-service-low-power")));
  objc_release(v58);
  v168 = v3;
  v171 = self;
  if ( v60 )
  {
    v62 = (unsigned __int8)objc_msgSend(v60, "isEqualToString:", CFSTR("true"));
    self->_lowPowerMode = v62;
    if ( (v62 & 1) == 0 )
    {
      lowPowerSystemDomainTrie = self->_lowPowerSystemDomainTrie;
      self->_lowPowerSystemDomainTrie = 0;
      goto LABEL_112;
    }
  }
  else
  {
    self->_lowPowerMode = 1;
  }
  v64 = (DLWDomainTrie *)objc_opt_new(&OBJC_CLASS___DLWDomainTrie, v61);
  v65 = self->_lowPowerSystemDomainTrie;
  self->_lowPowerSystemDomainTrie = v64;
  objc_release(v65);
  v66 = self->_lowPowerSystemDomainTrie;
  v67 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 2));
  -[DLWDomainTrie insertDomain:data:](v66, "insertDomain:data:", CFSTR("*.push.apple.com"), v67);
  objc_release(v67);
  v68 = self->_lowPowerSystemDomainTrie;
  v69 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 2));
  -[DLWDomainTrie insertDomain:data:](v68, "insertDomain:data:", CFSTR("*.push-apple.com.akadns.net"), v69);
  objc_release(v69);
  v194 = 0u;
  v195 = 0u;
  v192 = 0u;
  v193 = 0u;
  v70 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lowPowerSystemRules](self, "lowPowerSystemRules"));
  v71 = objc_msgSend(v70, "countByEnumeratingWithState:objects:count:", &v192, v202, 16);
  if ( v71 )
  {
    v72 = v71;
    v73 = *(_QWORD *)v193;
    do
    {
      for ( i = 0; i != v72; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v193 != v73 )
          objc_enumerationMutation(v70);
        v75 = *(_QWORD *)(*((_QWORD *)&v192 + 1) + 8LL * (_QWORD)i);
        v76 = self->_lowPowerSystemDomainTrie;
        v77 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 1));
        -[DLWDomainTrie insertDomain:data:](v76, "insertDomain:data:", v75, v77);
        objc_release(v77);
      }
      v72 = objc_msgSend(v70, "countByEnumeratingWithState:objects:count:", &v192, v202, 16);
    }
    while ( v72 );
  }
  objc_release(v70);
  v3 = v168;
  v78 = objc_retainAutoreleasedReturnValue(objc_msgSend(v168, "objectForKeyedSubscript:", CFSTR("low-power-system-domains")));
  v79 = objc_opt_class(&OBJC_CLASS___NSArray);
  if ( (objc_opt_isKindOfClass(v78, v79) & 1) != 0 )
  {
    v190 = 0u;
    v191 = 0u;
    v188 = 0u;
    v189 = 0u;
    v80 = objc_retain(v78);
    v81 = -[DLWDomainTrie countByEnumeratingWithState:objects:count:](
            v80,
            "countByEnumeratingWithState:objects:count:",
            &v188,
            v201,
            16);
    if ( v81 )
    {
      v82 = v81;
      v83 = *(_QWORD *)v189;
      do
      {
        for ( j = 0; j != v82; j = (char *)j + 1 )
        {
          if ( *(_QWORD *)v189 != v83 )
            objc_enumerationMutation(v80);
          v85 = *(void **)(*((_QWORD *)&v188 + 1) + 8LL * (_QWORD)j);
          if ( objc_msgSend(v85, "length") )
          {
            v86 = v171->_lowPowerSystemDomainTrie;
            v87 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 1));
            -[DLWDomainTrie insertDomain:data:](v86, "insertDomain:data:", v85, v87);
            objc_release(v87);
          }
        }
        v82 = -[DLWDomainTrie countByEnumeratingWithState:objects:count:](
                v80,
                "countByEnumeratingWithState:objects:count:",
                &v188,
                v201,
                16);
      }
      while ( v82 );
    }
    objc_release(v80);
    v3 = v168;
    self = v171;
  }
  -[DLWDomainTrie cleanup](self->_lowPowerSystemDomainTrie, "cleanup");
  lowPowerSystemDomainTrie = v78;
LABEL_112:
  objc_release(lowPowerSystemDomainTrie);
  v88 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("compatibility-mode")));
  objc_release(v60);
  if ( v88 )
    v89 = (int)objc_msgSend(v88, "intValue");
  else
    v89 = 0;
  self->_compatibilityMode = v89;
  v90 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("always-real-ip")));
  v166 = v90;
  if ( v90
    && (v91 = v90, v92 = objc_opt_class(&OBJC_CLASS___NSArray), (objc_opt_isKindOfClass(v91, v92) & 1) != 0)
    && objc_msgSend(v91, "count") )
  {
    v94 = (DLWDomainTrie *)objc_opt_new(&OBJC_CLASS___DLWDomainTrie, v93);
    alwaysRealIPTrie = self->_alwaysRealIPTrie;
    self->_alwaysRealIPTrie = v94;
    objc_release(alwaysRealIPTrie);
    v186 = 0u;
    v187 = 0u;
    v184 = 0u;
    v185 = 0u;
    v96 = objc_retain(v91);
    v97 = objc_msgSend(v96, "countByEnumeratingWithState:objects:count:", &v184, v200, 16);
    if ( v97 )
    {
      v98 = v97;
      v99 = *(_QWORD *)v185;
      do
      {
        for ( k = 0; k != v98; k = (char *)k + 1 )
        {
          if ( *(_QWORD *)v185 != v99 )
            objc_enumerationMutation(v96);
          v101 = *(_QWORD *)(*((_QWORD *)&v184 + 1) + 8LL * (_QWORD)k);
          v102 = self->_alwaysRealIPTrie;
          v103 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
          -[DLWDomainTrie insertDomain:data:](v102, "insertDomain:data:", v101, v103);
          objc_release(v103);
        }
        v98 = objc_msgSend(v96, "countByEnumeratingWithState:objects:count:", &v184, v200, 16);
      }
      while ( v98 );
    }
    objc_release(v96);
    -[DLWDomainTrie cleanup](self->_alwaysRealIPTrie, "cleanup");
    v3 = v168;
  }
  else
  {
    v104 = self->_alwaysRealIPTrie;
    self->_alwaysRealIPTrie = 0;
    objc_release(v104);
  }
  v105 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("hijack-dns")));
  if ( v105
    && (v106 = objc_opt_class(&OBJC_CLASS___NSArray), (objc_opt_isKindOfClass(v105, v106) & 1) != 0)
    && objc_msgSend(v105, "count") )
  {
    hijackDnsSet = (DLWHijackDnsSet *)objc_opt_new(&OBJC_CLASS___DLWHijackDnsSet, v107);
    v180 = 0u;
    v181 = 0u;
    v182 = 0u;
    v183 = 0u;
    v109 = objc_retain(v105);
    v110 = objc_msgSend(v109, "countByEnumeratingWithState:objects:count:", &v180, v199, 16);
    if ( v110 )
    {
      v111 = v110;
      v112 = *(_QWORD *)v181;
      do
      {
        for ( m = 0; m != v111; m = (char *)m + 1 )
        {
          if ( *(_QWORD *)v181 != v112 )
            objc_enumerationMutation(v109);
          -[DLWHijackDnsSet addRule:](hijackDnsSet, "addRule:", *(_QWORD *)(*((_QWORD *)&v180 + 1) + 8LL * (_QWORD)m));
        }
        v111 = objc_msgSend(v109, "countByEnumeratingWithState:objects:count:", &v180, v199, 16);
      }
      while ( v111 );
    }
    objc_release(v109);
    if ( -[DLWHijackDnsSet countOfRules](hijackDnsSet, "countOfRules") )
      v114 = hijackDnsSet;
    else
      v114 = 0;
    objc_storeStrong((id *)&self->_hijackDnsSet, v114);
  }
  else
  {
    hijackDnsSet = self->_hijackDnsSet;
    self->_hijackDnsSet = 0;
  }
  objc_release(hijackDnsSet);
  v115 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("dns-server")));
  v116 = (NSArray *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager parseDnsServers:](self, "parseDnsServers:", v115));
  DNSServers = self->_DNSServers;
  self->_DNSServers = v116;
  objc_release(DNSServers);
  objc_release(v115);
  v118 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("direct-dns-server")));
  v119 = (NSArray *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager parseDnsServers:](self, "parseDnsServers:", v118));
  directDNSServers = self->_directDNSServers;
  self->_directDNSServers = v119;
  objc_release(directDNSServers);
  objc_release(v118);
  v121 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("fallback-dns-server")));
  v122 = (NSArray *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager parseDnsServers:](self, "parseDnsServers:", v121));
  fallbackDNSServers = self->_fallbackDNSServers;
  self->_fallbackDNSServers = v122;
  objc_release(fallbackDNSServers);
  objc_release(v121);
  v124 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("proxy-dns-server")));
  v125 = (NSArray *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager parseDnsServers:](self, "parseDnsServers:", v124));
  proxyDNSServers = self->_proxyDNSServers;
  self->_proxyDNSServers = v125;
  objc_release(proxyDNSServers);
  objc_release(v124);
  v127 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("udp-policy-not-supported-behaviour")));
  objc_release(v88);
  v164 = v127;
  if ( v127 )
  {
    udpPolicyNotSupportedBehaviour = objc_retainAutoreleasedReturnValue(objc_msgSend(v127, "uppercaseString"));
    objc_storeStrong((id *)&self->_udpPolicyNotSupportedBehaviour, udpPolicyNotSupportedBehaviour);
  }
  else
  {
    udpPolicyNotSupportedBehaviour = self->_udpPolicyNotSupportedBehaviour;
    self->_udpPolicyNotSupportedBehaviour = (NSString *)CFSTR("DIRECT");
  }
  v165 = v105;
  objc_release(udpPolicyNotSupportedBehaviour);
  v129 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("udp-whitelist")));
  v163 = v129;
  if ( v129 && (v130 = v129, objc_msgSend(v129, "length")) )
  {
    udpWhitelist = (NSIndexSet *)objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v131);
    v176 = 0u;
    v177 = 0u;
    v178 = 0u;
    v179 = 0u;
    obj = objc_retain(objc_retainAutoreleasedReturnValue(objc_msgSend(v130, "componentsSeparatedByString:", CFSTR(","))));
    v133 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v176, v198, 16);
    if ( v133 )
    {
      v134 = v133;
      v135 = *(_QWORD *)v177;
      v136 = CFSTR("-");
      do
      {
        v137 = 0;
        v169 = v134;
        do
        {
          if ( *(_QWORD *)v177 != v135 )
            objc_enumerationMutation(obj);
          v138 = objc_retainAutoreleasedReturnValue(objc_msgSend(*(id *)(*((_QWORD *)&v176 + 1) + 8LL * (_QWORD)v137), "dlw_stripSpace"));
          if ( (unsigned int)objc_msgSend(v138, "containsString:", v136) )
          {
            v139 = v135;
            v140 = udpWhitelist;
            v141 = v136;
            v142 = objc_retainAutoreleasedReturnValue(objc_msgSend(v138, "componentsSeparatedByString:", v136));
            v143 = objc_retainAutoreleasedReturnValue(objc_msgSend(v142, "firstObject"));
            v144 = objc_retainAutoreleasedReturnValue(objc_msgSend(v143, "dlw_stripSpace"));
            v145 = (unsigned __int16)objc_msgSend(v144, "intValue");
            objc_release(v144);
            objc_release(v143);
            v146 = objc_retainAutoreleasedReturnValue(objc_msgSend(v142, "lastObject"));
            v147 = objc_retainAutoreleasedReturnValue(objc_msgSend(v146, "dlw_stripSpace"));
            v148 = (unsigned __int16)objc_msgSend(v147, "intValue");
            objc_release(v147);
            objc_release(v146);
            v149 = v145;
            if ( v148 <= (unsigned int)v145 )
            {
              v3 = v168;
              udpWhitelist = v140;
              if ( v148 == (_DWORD)v149 )
                -[NSIndexSet addIndex:](v140, "addIndex:");
            }
            else
            {
              udpWhitelist = v140;
              -[NSIndexSet addIndexesInRange:](v140, "addIndexesInRange:", v149, v148 - (int)v149 + 1);
              v3 = v168;
            }
            objc_release(v142);
            v136 = v141;
            v135 = v139;
            v134 = v169;
          }
          else if ( objc_msgSend(v138, "length") )
          {
            -[NSIndexSet addIndex:](udpWhitelist, "addIndex:", (unsigned __int16)objc_msgSend(v138, "intValue"));
          }
          objc_release(v138);
          v137 = (char *)v137 + 1;
        }
        while ( v134 != v137 );
        v134 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v176, v198, 16);
      }
      while ( v134 );
    }
    objc_release(obj);
    if ( -[NSIndexSet count](udpWhitelist, "count") )
      v150 = udpWhitelist;
    else
      v150 = 0;
    self = v171;
    objc_storeStrong((id *)&v171->_udpWhitelist, v150);
    objc_release(obj);
  }
  else
  {
    udpWhitelist = self->_udpWhitelist;
    self->_udpWhitelist = 0;
  }
  objc_release(udpWhitelist);
  v151 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("force-http-engine-hosts")));
  if ( objc_msgSend(v151, "length") )
  {
    -[DLWRuleManager parseHttpHosts:](self, "parseHttpHosts:", v151);
  }
  else
  {
    httpHostsTrie = self->_httpHostsTrie;
    self->_httpHostsTrie = 0;
    objc_release(httpHostsTrie);
  }
  v197[0] = CFSTR("tun-excluded-routes");
  v197[1] = CFSTR("bypass-tun");
  v197[2] = CFSTR("tun-included-routes");
  v197[3] = CFSTR("skip-proxy");
  v153 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v197, 4));
  v154 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
  v172 = 0u;
  v173 = 0u;
  v174 = 0u;
  v175 = 0u;
  v155 = objc_retain(v153);
  v156 = -[NSArray countByEnumeratingWithState:objects:count:](
           v155,
           "countByEnumeratingWithState:objects:count:",
           &v172,
           v196,
           16);
  if ( v156 )
  {
    v157 = v156;
    v158 = *(_QWORD *)v173;
    do
    {
      for ( n = 0; n != v157; n = (char *)n + 1 )
      {
        if ( *(_QWORD *)v173 != v158 )
          objc_enumerationMutation(v155);
        v160 = *(_QWORD *)(*((_QWORD *)&v172 + 1) + 8LL * (_QWORD)n);
        v161 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", v160));
        if ( v161 )
        {
          v162 = objc_opt_class(&OBJC_CLASS___NSArray);
          if ( (objc_opt_isKindOfClass(v161, v162) & 1) != 0 )
          {
            if ( objc_msgSend(v161, "count") )
              objc_msgSend(v154, "setObject:forKeyedSubscript:", v161, v160);
          }
        }
        objc_release(v161);
      }
      v157 = -[NSArray countByEnumeratingWithState:objects:count:](
               v155,
               "countByEnumeratingWithState:objects:count:",
               &v172,
               v196,
               16);
    }
    while ( v157 );
  }
  objc_release(v155);
  objc_storeStrong((id *)&v171->_general, v154);
  objc_release(v154);
  objc_release(v155);
  objc_release(v151);
  objc_release(v163);
  objc_release(v165);
  objc_release(v166);
  objc_release(v164);
  objc_release(v3);
  objc_autoreleasePoolPop(context);
}
