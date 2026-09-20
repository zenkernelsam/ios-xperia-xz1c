// -[DLWRuleManager setupTrieRule] @ 0x100087918
void __cdecl -[DLWRuleManager setupTrieRule](DLWRuleManager *self, SEL a2)
{
  id v3; // x27
  DLWTrieRule *v4; // x21
  DLWTrieRule *v5; // x22
  unsigned __int64 v6; // x26
  DLWTrieRule *v7; // x23
  unsigned __int64 v8; // x22
  DLWTrieRule *v9; // x24
  unsigned __int64 v10; // x23
  NSArray *v11; // x24
  NSDictionary *v12; // x25
  unsigned __int8 v13; // w21
  __int64 v14; // x8
  __int64 v15; // x9
  NSDictionary *v16; // x24
  NSEnumerator *v17; // x23
  void *v18; // x0
  void *v19; // x24
  __int64 v20; // x28
  __int64 v21; // x19
  void *i; // x21
  NSArray *v23; // x26
  unsigned __int64 v24; // x25
  void *v25; // x22
  NSArray *v26; // x19
  void *v27; // x21
  NSArray *v28; // x23
  id v29; // x24
  NSUInteger v30; // x27
  NSArray *v31; // x20
  unsigned __int64 v32; // x21
  NSDictionary *v33; // x26
  id v34; // x19
  NSArray *v35; // x27
  NSArray *v36; // x28
  DLWRuleManager *v37; // x0
  __int64 v38; // x2
  NSUInteger v39; // [xsp+38h] [xbp-168h]
  unsigned __int64 v40; // [xsp+50h] [xbp-150h]
  void *v41; // [xsp+58h] [xbp-148h]
  void *v42; // [xsp+60h] [xbp-140h]
  DLWLogger *v43; // [xsp+68h] [xbp-138h]
  NSDictionary *v44; // [xsp+70h] [xbp-130h]
  id v45; // [xsp+70h] [xbp-130h]
  NSDictionary *v46; // [xsp+78h] [xbp-128h]
  NSArray *v47; // [xsp+78h] [xbp-128h]
  __int128 v48; // [xsp+80h] [xbp-120h] BYREF
  __int128 v49; // [xsp+90h] [xbp-110h]
  __int128 v50; // [xsp+A0h] [xbp-100h]
  __int128 v51; // [xsp+B0h] [xbp-F0h]
  _BYTE v52[128]; // [xsp+C0h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleFilePath](self, "ruleFilePath"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager trieRule](self, "trieRule"));
  -[DLWTrieRule loadAtPath:](v4, "loadAtPath:", v3);
  objc_release(v4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager trieRule](self, "trieRule"));
  v6 = -[DLWTrieRule ipRules](v5, "ipRules");
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager trieRule](self, "trieRule"));
  v8 = -[DLWTrieRule domainRules](v7, "domainRules");
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager trieRule](self, "trieRule"));
  v10 = -[DLWTrieRule finalRule](v9, "finalRule");
  objc_release(v9);
  if ( v6 | v8 )
    goto LABEL_6;
  v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager userAgents](self, "userAgents"));
  if ( -[NSArray count](v11, "count") )
    goto LABEL_5;
  v12 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager geoips](self, "geoips"));
  if ( -[NSDictionary count](v12, "count") )
  {
    objc_release(v12);
LABEL_5:
    objc_release(v11);
    goto LABEL_6;
  }
  v32 = v6;
  v33 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager asns](self, "asns"));
  if ( -[NSDictionary count](v33, "count") || -[DLWRuleManager IPCIDRCount](self, "IPCIDRCount") )
  {
    objc_release(v33);
    objc_release(v12);
    objc_release(v11);
LABEL_33:
    v6 = v32;
    goto LABEL_6;
  }
  v34 = v3;
  v35 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager domainWildcards](self, "domainWildcards"));
  if ( -[NSArray count](v35, "count") )
  {
LABEL_39:
    objc_release(v35);
    objc_release(v33);
    objc_release(v12);
    objc_release(v11);
    v3 = v34;
    goto LABEL_33;
  }
  v36 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager urlRewrites](self, "urlRewrites"));
  if ( -[NSArray count](v36, "count") )
  {
LABEL_38:
    objc_release(v36);
    goto LABEL_39;
  }
  v47 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager logicalRules](self, "logicalRules"));
  if ( -[NSArray count](v47, "count") )
  {
    objc_release(v47);
    goto LABEL_38;
  }
  v45 = -[DLWRuleManager routingType](self, "routingType");
  objc_release(v47);
  objc_release(v36);
  objc_release(v35);
  objc_release(v33);
  objc_release(v12);
  objc_release(v11);
  v3 = v34;
  v6 = v32;
  if ( !v45 )
  {
    if ( (v10 & 0x400000010LL) == 0x10 )
    {
      v37 = self;
      v38 = 1;
    }
    else
    {
      if ( (v10 & 0x400000000LL) != 0 )
        goto LABEL_6;
      v37 = self;
      v38 = 2;
    }
    -[DLWRuleManager setRoutingType:](v37, "setRoutingType:", v38);
  }
LABEL_6:
  if ( v10 )
    v13 = v10;
  else
    v13 = 71;
  if ( (v13 & 0x10) != 0 && BYTE1(v10) >> 6 == 1 )
    -[DLWRuleManager setDnsDirectFallbackProxy:](self, "setDnsDirectFallbackProxy:", 1);
  v14 = (v10 >> 8) & 0xF;
  if ( (v13 & 0x10) != 0 )
    v14 = (v10 >> 8) & 0x3F;
  v15 = (v10 >> 8) & 0xF | 0x20;
  if ( (v13 & 0x10) != 0 )
    v15 = (v10 >> 8) & 0x3F | 0x80;
  if ( !v6 )
    v14 = v15;
  -[DLWRuleManager setFinalValue:](
    self,
    "setFinalValue:",
    (((v10 & 0xFFFFFFFF00000000LL) + (v14 << 8)) | v13) + 4294901760u);
  v50 = 0u;
  v51 = 0u;
  v48 = 0u;
  v49 = 0u;
  v16 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager scripts](self, "scripts"));
  v17 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectEnumerator](v16, "objectEnumerator"));
  objc_release(v16);
  v18 = -[NSEnumerator countByEnumeratingWithState:objects:count:](
          v17,
          "countByEnumeratingWithState:objects:count:",
          &v48,
          v52,
          16);
  if ( v18 )
  {
    v19 = v18;
    v20 = 0;
    v21 = *(_QWORD *)v49;
    do
    {
      for ( i = 0; i != v19; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v49 != v21 )
          objc_enumerationMutation(v17);
        v20 += (__int64)objc_msgSend(*(id *)(*((_QWORD *)&v48 + 1) + 8LL * (_QWORD)i), "count");
      }
      v19 = -[NSEnumerator countByEnumeratingWithState:objects:count:](
              v17,
              "countByEnumeratingWithState:objects:count:",
              &v48,
              v52,
              16);
    }
    while ( v19 );
  }
  else
  {
    v20 = 0;
  }
  objc_release(v17);
  if ( byte_100804E10 == 1 )
  {
    v43 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v46 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager asns](self, "asns"));
    v42 = -[NSDictionary count](v46, "count");
    v44 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager geoips](self, "geoips"));
    v41 = -[NSDictionary count](v44, "count");
    v40 = v6;
    v23 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager userAgents](self, "userAgents"));
    v24 = v8;
    v25 = -[NSArray count](v23, "count");
    v26 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager domainWildcards](self, "domainWildcards"));
    v27 = -[NSArray count](v26, "count");
    v28 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager urlRewrites](self, "urlRewrites"));
    v29 = v3;
    v30 = -[NSArray count](v28, "count");
    v31 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager logicalRules](self, "logicalRules"));
    v39 = v30;
    v3 = v29;
    -[DLWLogger log:format:](
      v43,
      "log:format:",
      3,
      CFSTR("rule manager rule summary => domain:%ld, ip:%ld, asns:%ld, geoip:%ld, script:%ld, user-agent:%ld, domain-wildcards:%ld, url-rewrite:%ld, logical-rules:%ld"),
      v24,
      v40,
      v42,
      v41,
      v20,
      v25,
      v27,
      v39,
      -[NSArray count](v31, "count"));
    objc_release(v31);
    objc_release(v28);
    objc_release(v26);
    objc_release(v23);
    objc_release(v44);
    objc_release(v46);
    objc_release(v43);
  }
  objc_release(v3);
}
