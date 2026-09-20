// -[DLWRuleManager parseHosts] @ 0x10008d1e8
void __cdecl -[DLWRuleManager parseHosts](DLWRuleManager *self, SEL a2)
{
  id v3; // x19
  void *v4; // x0
  void *v5; // x21
  void *v6; // x2
  void *v7; // x21
  void *v8; // x22
  void *v9; // x21
  void *v10; // x22
  void *v11; // x21
  void *v12; // x22
  void *v13; // x21
  void *v14; // x22
  __int64 v15; // x1
  void *v16; // x21
  id v17; // x21
  _QWORD v18[4]; // [xsp+0h] [xbp-50h] BYREF
  id v19; // [xsp+20h] [xbp-30h]
  DLWRuleManager *v20; // [xsp+28h] [xbp-28h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("host")));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("assigningDNSServers")));
  v5 = v4;
  if ( v4 )
    v6 = v4;
  else
    v6 = (void *)__NSArray0__;
  -[DLWRuleManager setAssigningDNSServers:](self, "setAssigningDNSServers:", v6);
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("wildcards")));
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("wildcards")));
    -[DLWRuleManager setWildcardCount:](self, "setWildcardCount:", (unsigned int)objc_msgSend(v8, "unsignedIntValue"));
    objc_release(v8);
  }
  else
  {
    -[DLWRuleManager setWildcardCount:](self, "setWildcardCount:", 0);
  }
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("numberOfHosts")));
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("numberOfHosts")));
    -[DLWRuleManager setHostCount:](self, "setHostCount:", (unsigned int)objc_msgSend(v10, "unsignedIntValue"));
    objc_release(v10);
  }
  else
  {
    -[DLWRuleManager setHostCount:](self, "setHostCount:", 0);
  }
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("minHostLength")));
  if ( v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("minHostLength")));
    -[DLWRuleManager setMinHostLength:](self, "setMinHostLength:", (unsigned int)objc_msgSend(v12, "unsignedIntValue"));
    objc_release(v12);
  }
  else
  {
    -[DLWRuleManager setMinHostLength:](self, "setMinHostLength:", 0);
  }
  objc_release(v11);
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("maxHostLength")));
  if ( v13 )
  {
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("maxHostLength")));
    -[DLWRuleManager setMaxHostLength:](self, "setMaxHostLength:", (unsigned int)objc_msgSend(v14, "unsignedIntValue"));
    objc_release(v14);
  }
  else
  {
    -[DLWRuleManager setMaxHostLength:](self, "setMaxHostLength:", 0);
  }
  objc_release(v13);
  if ( -[DLWRuleManager hostCount](self, "hostCount") <= 0 )
  {
    -[DLWRuleManager setHostTrie:](self, "setHostTrie:", 0);
  }
  else
  {
    v16 = (void *)objc_opt_new(&OBJC_CLASS___DLWDomainTrie, v15);
    -[DLWRuleManager setHostTrie:](self, "setHostTrie:", v16);
    objc_release(v16);
  }
  if ( -[DLWRuleManager hostCount](self, "hostCount") >= 1 && -[DLWRuleManager hostCount](self, "hostCount") <= 1023 )
  {
    v18[0] = _NSConcreteStackBlock;
    v18[1] = 3254779904LL;
    v18[2] = sub_10008D4EC;
    v18[3] = &unk_10071A0F8;
    v19 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager fileName](self, "fileName"));
    v20 = self;
    v17 = objc_retain(v19);
    -[DLWRuleManager queryWithName:block:](self, "queryWithName:block:", v17, v18);
    objc_release(v19);
    objc_release(v17);
  }
  objc_release(v3);
}
