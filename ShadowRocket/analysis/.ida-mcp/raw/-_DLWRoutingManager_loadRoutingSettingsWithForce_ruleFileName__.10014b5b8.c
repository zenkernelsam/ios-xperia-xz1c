// -[DLWRoutingManager loadRoutingSettingsWithForce:ruleFileName:] @ 0x10014b5b8
void __cdecl -[DLWRoutingManager loadRoutingSettingsWithForce:ruleFileName:](
        DLWRoutingManager *self,
        SEL a2,
        bool a3,
        id a4)
{
  NSString *v6; // x20
  DLWLogger *v7; // x22
  DLWSentinel *v8; // x22
  DLWLogger *v9; // x22
  DLWLogger *v10; // x20
  DLWSceneItem *v11; // x0
  DLWSceneItem *v12; // x20
  DLWSceneItem *v13; // x22
  NSString *v14; // x23
  NSUInteger v15; // x24
  DLWSceneItem *v16; // x22
  NSString *v17; // x0
  DLWLogger *v18; // x22
  signed __int64 v19; // x22
  NSString *v20; // x0
  NSString *v21; // x21
  NSString *v22; // x23
  signed __int64 v23; // x24
  DLWRuleManager *v24; // x19
  DLWLogger *v25; // x21
  NSString *v26; // x21

  v6 = (NSString *)objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("route manager load sentinel"));
    objc_release(v7);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager sentinel](self, "sentinel"));
  -[DLWSentinel increase](v8, "increase");
  objc_release(v8);
  if ( byte_100804E10 == 1 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v9, "log:format:", 3, CFSTR("route manager load settings"));
    objc_release(v9);
  }
  -[DLWRoutingManager prepareSettings](self, "prepareSettings");
  if ( !v6 )
  {
    if ( byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("route manager load scene"));
      objc_release(v10);
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
    if ( v11
      && (v12 = v11,
          v13 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene")),
          v14 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem rule](v13, "rule")),
          v15 = -[NSString length](v14, "length"),
          objc_release(v14),
          objc_release(v13),
          objc_release(v12),
          v15) )
    {
      v16 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
      v17 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem rule](v16, "rule"));
    }
    else
    {
      v16 = (DLWSceneItem *)objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
      v17 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem configRuleFileName](v16, "configRuleFileName"));
    }
    v6 = v17;
    objc_release(v16);
  }
  if ( byte_100804E10 == 1 )
  {
    v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v18, "log:format:", 3, CFSTR("route manager load routing type"));
    objc_release(v18);
  }
  v19 = -[DLWRoutingManager parseRoutingType](self, "parseRoutingType");
  if ( a3 )
    goto LABEL_22;
  v20 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager lastRuleFileName](self, "lastRuleFileName"));
  if ( !v20 )
    goto LABEL_22;
  v21 = v20;
  v22 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager lastRuleFileName](self, "lastRuleFileName"));
  if ( !-[NSString isEqualToString:](v6, "isEqualToString:", v22) )
  {
    objc_release(v22);
    objc_release(v21);
    goto LABEL_22;
  }
  v23 = -[DLWRoutingManager lastRoutingType](self, "lastRoutingType");
  objc_release(v22);
  objc_release(v21);
  if ( v19 != v23 )
  {
LABEL_22:
    if ( byte_100804E10 == 1 )
    {
      v25 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v25, "log:format:", 3, CFSTR("route manager load rule file %@"), v6);
      objc_release(v25);
    }
    v26 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager lastRuleFileName](self, "lastRuleFileName"));
    -[DLWRoutingManager setRuleFileChanged:](
      self,
      "setRuleFileChanged:",
      (unsigned int)-[NSString isEqualToString:](v6, "isEqualToString:", v26) ^ 1);
    objc_release(v26);
    -[DLWRoutingManager setLastRuleFileName:](self, "setLastRuleFileName:", v6);
    -[DLWRoutingManager setLastRoutingType:](self, "setLastRoutingType:", v19);
    v24 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    -[DLWRuleManager loadWithFileName:routingType:](v24, "loadWithFileName:routingType:", v6, v19);
    goto LABEL_25;
  }
  -[DLWRoutingManager setRuleFileChanged:](self, "setRuleFileChanged:", 0);
  if ( byte_100804E10 == 1 )
  {
    v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWRuleManager log:format:](v24, "log:format:", 3, CFSTR("route manager skip load rule file => %@"), v6);
LABEL_25:
    objc_release(v24);
  }
  objc_release(v6);
}
