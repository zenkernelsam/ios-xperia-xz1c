// -[DLWPolicyFeedback fallback] @ 0x1000a1210
void __cdecl -[DLWPolicyFeedback fallback](DLWPolicyFeedback *self, SEL a2)
{
  DLWServer *server; // x0
  DLWLogger *v4; // x20
  DLWRuleManager *v5; // x21
  id v6; // x22
  const __CFString *v7; // x0
  __CFString *v8; // x23
  const __CFString *v9; // x24
  DLWRuleManager *v10; // x0
  id group; // x20
  id *p_group; // x21
  __int64 v13; // x0
  char isKindOfClass; // w0
  DLWLogger *v15; // x21
  id v16; // x19
  void *v17; // x22
  DLWRuleManager *v18; // x19
  __int64 v19; // x0
  id v20; // x0
  id v21; // x21
  DLWRoutingManager *v22; // x20
  _QWORD v23[5]; // [xsp+28h] [xbp-58h] BYREF

  server = self->_server;
  if ( server )
  {
    if ( -[DLWServer supportsFallback](server, "supportsFallback") )
    {
      if ( byte_100804E10 != 1 )
        return;
      v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v5 = (DLWRuleManager *)objc_retainAutoreleasedReturnValue(-[DLWPolicyFeedback serverLogName](self, "serverLogName"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWPolicyFeedback groupLogName](self, "groupLogName"));
      v7 = (const __CFString *)objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](self->_server, "localizedDescription"));
      v8 = (__CFString *)v7;
      if ( v7 )
        v9 = v7;
      else
        v9 = CFSTR("DIRECT");
      -[DLWLogger log:format:](
        v4,
        "log:format:",
        3,
        CFSTR("policy feedback <%@> proxy group [%@] server => %@ fails => %d"),
        v5,
        v6,
        v9,
        -[DLWServer fails](self->_server, "fails"));
      objc_release(v8);
      objc_release(v6);
      v10 = v5;
      goto LABEL_16;
    }
    p_group = &self->_group;
    group = self->_group;
    if ( !group )
      goto LABEL_18;
  }
  else
  {
    p_group = &self->_group;
    group = self->_group;
    if ( !group )
      return;
  }
  v13 = objc_opt_class(&OBJC_CLASS___DLWPolicyGroup);
  isKindOfClass = objc_opt_isKindOfClass(group, v13);
  group = *p_group;
  if ( (isKindOfClass & 1) != 0 )
  {
    v4 = (DLWLogger *)objc_retain(group);
    if ( ((unsigned int)-[DLWLogger isFallback](v4, "isFallback") & 1) != 0 )
    {
      if ( byte_100804E10 == 1 )
      {
        v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWPolicyFeedback serverLogName](self, "serverLogName"));
        v17 = objc_retainAutoreleasedReturnValue(-[DLWLogger name](v4, "name"));
        -[DLWLogger log:format:](
          v15,
          "log:format:",
          3,
          CFSTR("policy feedback <%@> proxy group [%@] fallback"),
          v16,
          v17);
        objc_release(v17);
        objc_release(v16);
        objc_release(v15);
      }
      -[DLWLogger next](v4, "next");
      v18 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      -[DLWRuleManager reloadRouting](v18, "reloadRouting");
      v10 = v18;
LABEL_16:
      objc_release(v10);
      objc_release(v4);
      return;
    }
    objc_release(v4);
    group = *p_group;
  }
LABEL_18:
  v19 = objc_opt_class(&OBJC_CLASS___DLWGroup);
  if ( (objc_opt_isKindOfClass(group, v19) & 1) != 0 )
    v20 = *p_group;
  else
    v20 = 0;
  v21 = objc_retain(v20);
  v22 = objc_retainAutoreleasedReturnValue(+[DLWRoutingManager sharedInstance](&OBJC_CLASS___DLWRoutingManager, "sharedInstance"));
  v23[0] = _NSConcreteStackBlock;
  v23[1] = 3254779904LL;
  v23[2] = sub_1000A14C8;
  v23[3] = &unk_10071A610;
  v23[4] = self;
  -[DLWRoutingManager fallbackWithGroup:block:](v22, "fallbackWithGroup:block:", v21, v23);
  objc_release(v22);
  objc_release(v21);
}
