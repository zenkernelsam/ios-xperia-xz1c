// -[DLWRuleManager loadWithFileName:routingType:] @ 0x10008708c
void __cdecl -[DLWRuleManager loadWithFileName:routingType:](DLWRuleManager *self, SEL a2, id a3, signed __int64 a4)
{
  id v5; // x23
  __int64 v6; // x1
  id v7; // x19
  NSObject *v8; // x20
  void *v9; // x20
  DLWRuleManager *v10; // x21
  void *v11; // x24
  __int64 v12; // x1
  void *v13; // x24
  void *v14; // x25
  void *v15; // x24
  void *v16; // x24
  DLWLogger *v17; // x23
  NSArray *v18; // x24
  void *v19; // x25
  NSMutableDictionary *v20; // x26
  DLWLogger *v21; // x22
  __int64 v22; // x22
  DLWTrieRule *v23; // x22
  DLWLogger *v24; // x0
  DLWLogger *v25; // x23
  const __CFString *v26; // x8
  FMDatabase *v27; // x22
  FMDatabase *v28; // x22
  id v29; // x22
  NSObject *v30; // x22

  v5 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue((id)sub_100086B80(v5, v6));
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "reloadLock"));
  dispatch_semaphore_wait(v8, 0xFFFFFFFFFFFFFFFFLL);
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "currentManager"));
  v10 = objc_alloc_init(&OBJC_CLASS___DLWRuleManager);
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "reloadLock"));
  -[DLWRuleManager setLock:](v10, "setLock:", v11);
  objc_release(v11);
  -[DLWRuleManager setRoutingType:](v10, "setRoutingType:", a4);
  -[DLWRuleManager setIPCIDRCount:](v10, "setIPCIDRCount:", 0);
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "state"));
  if ( v13 )
  {
    -[DLWRuleManager setState:](v10, "setState:", v13);
  }
  else
  {
    v14 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v12);
    -[DLWRuleManager setState:](v10, "setState:", v14);
    objc_release(v14);
  }
  objc_release(v13);
  v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "mmdb"));
  -[DLWRuleManager setMmdb:](v10, "setMmdb:", v15);
  objc_release(v15);
  v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "asnMmdb"));
  -[DLWRuleManager setAsnMmdb:](v10, "setAsnMmdb:", v16);
  objc_release(v16);
  -[DLWRuleManager loadWithFileName:](v10, "loadWithFileName:", v5);
  objc_release(v5);
  -[DLWRuleManager parseGeneral](v10, "parseGeneral");
  -[DLWRuleManager parseUserAgents](v10, "parseUserAgents");
  -[DLWRuleManager parseDomainWildcards](v10, "parseDomainWildcards");
  -[DLWRuleManager parseHTTPRewrites](v10, "parseHTTPRewrites");
  -[DLWRuleManager parseRewrites](v10, "parseRewrites");
  -[DLWRuleManager parseProxyNames](v10, "parseProxyNames");
  -[DLWRuleManager parseScripts](v10, "parseScripts");
  -[DLWRuleManager parseMitm](v10, "parseMitm");
  -[DLWRuleManager parsePolicyGroups](v10, "parsePolicyGroups");
  if ( byte_100804E10 == 1 )
  {
    v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager proxies](v10, "proxies"));
    v19 = -[NSArray count](v18, "count");
    v20 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](v10, "policyGroups"));
    -[DLWLogger log:format:](
      v17,
      "log:format:",
      3,
      CFSTR("rule manager compiled policy summary => proxies:%ld, groups:%ld"),
      v19,
      -[NSMutableDictionary count](v20, "count"));
    objc_release(v20);
    objc_release(v18);
    objc_release(v17);
  }
  if ( a4 == 1 )
  {
    if ( byte_100804E10 )
    {
      v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v21, "log:format:", 3, CFSTR("rule manager skip rule when global routing is proxy"));
      objc_release(v21);
    }
    -[DLWRuleManager resetCidrs](v10, "resetCidrs");
    -[DLWRuleManager setAssigningDNSServers:](v10, "setAssigningDNSServers:", __NSArray0__);
    v22 = __NSDictionary0__;
    -[DLWRuleManager setGeoips:](v10, "setGeoips:", __NSDictionary0__);
    -[DLWRuleManager setAsns:](v10, "setAsns:", v22);
    -[DLWRuleManager setDstPortMap:](v10, "setDstPortMap:", 0);
    -[DLWRuleManager setMmdb:](v10, "setMmdb:", 0);
    -[DLWRuleManager setAsnMmdb:](v10, "setAsnMmdb:", 0);
    v23 = objc_alloc_init(&OBJC_CLASS___DLWTrieRule);
    -[DLWRuleManager setTrieRule:](v10, "setTrieRule:", v23);
    objc_release(v23);
    -[DLWRuleManager prepareLogicalRules](v10, "prepareLogicalRules");
  }
  else
  {
    if ( byte_100804E10 )
    {
      v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v25 = v24;
      v26 = CFSTR("direct");
      if ( !a4 )
        v26 = CFSTR("config");
      -[DLWLogger log:format:](v24, "log:format:", 3, CFSTR("rule manager use rule when global routing is %@"), v26);
      objc_release(v25);
    }
    -[DLWRuleManager parseRuleSets](v10, "parseRuleSets");
    -[DLWRuleManager parseDstPorts](v10, "parseDstPorts");
    -[DLWRuleManager parseGeoips](v10, "parseGeoips");
    -[DLWRuleManager parseAsns](v10, "parseAsns");
    -[DLWRuleManager setupCidrs](v10, "setupCidrs");
    -[DLWRuleManager setupMmdb](v10, "setupMmdb");
    -[DLWRuleManager prepareLogicalRules](v10, "prepareLogicalRules");
    -[DLWRuleManager setupTrieRule](v10, "setupTrieRule");
  }
  -[DLWRuleManager parseHosts](v10, "parseHosts");
  -[DLWRuleManager setupRoutingResult](v10, "setupRoutingResult");
  if ( -[DLWRuleManager hostCount](v10, "hostCount") <= 1023 )
  {
    v27 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager db](v10, "db"));
    objc_release(v27);
    if ( v27 )
    {
      v28 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager db](v10, "db"));
      -[FMDatabase close](v28, "close");
      objc_release(v28);
      -[DLWRuleManager setDb:](v10, "setDb:", 0);
    }
  }
  objc_msgSend(v9, "recycle");
  objc_msgSend(v7, "setCurrentManager:", v10);
  if ( ((unsigned int)objc_msgSend(v7, "serverNotificationRegistered") & 1) == 0 )
  {
    objc_msgSend(v7, "setServerNotificationRegistered:", 1);
    v29 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
    objc_msgSend(v29, "notifyWithBlock:", &stru_10071A078);
    objc_release(v29);
  }
  v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "reloadLock"));
  dispatch_semaphore_signal(v30);
  objc_release(v30);
  objc_release(v10);
  objc_release(v9);
  objc_release(v7);
}
