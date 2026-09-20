// -[DLWProxyStream parsePipelineRequestWithData:] @ 0x100196f38
void __cdecl -[DLWProxyStream parsePipelineRequestWithData:](DLWProxyStream *self, SEL a2, id a3)
{
  NSNumber *v3; // x22
  DLWRuleResult *v4; // x23
  id v6; // x19
  id v7; // x21
  DLWLogger *v8; // x21
  NSString *v9; // x24
  DLWRuleResult *v10; // x21
  DLWRegexRule *v11; // x0
  DLWRegexRule *v12; // x24
  NSString *v13; // x25
  NSString *v14; // x26
  unsigned int v15; // w27
  NSString *v16; // x21
  NSString *v17; // x21
  unsigned int v18; // w24
  unsigned int v19; // w25
  NSString *v20; // x0
  NSString *v21; // x21
  NSString *v22; // x22
  NSString *v23; // x23
  unsigned __int8 v24; // w24
  DLWRuleResult *v25; // x21
  _QWORD v26[4]; // [xsp+18h] [xbp-88h] BYREF
  id v27; // [xsp+38h] [xbp-68h]
  id v28; // [xsp+40h] [xbp-60h] BYREF
  id location; // [xsp+48h] [xbp-58h] BYREF

  v6 = objc_retain(a3);
  if ( !-[DLWBaseStream type](self, "type") )
  {
LABEL_5:
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastUrl](self, "lastUrl"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
      -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("proxy stream <%@> http pipeline %@ => %@"), v3, v4, v9);
      objc_release(v9);
      objc_release(v4);
      objc_release(v3);
      objc_release(v8);
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult regex](v10, "regex"));
    if ( v11 )
    {
      v3 = (NSNumber *)v11;
      v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult regex](v4, "regex"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule url](v12, "url"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
      v15 = -[NSString isEqualToString:](v13, "isEqualToString:", v14);
      objc_release(v14);
      objc_release(v13);
      objc_release(v12);
      objc_release(v4);
      objc_release(v3);
      objc_release(v10);
      if ( v15 )
      {
        v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastUrl](self, "lastUrl"));
        -[DLWScriptStream setUrl:](self, "setUrl:", v16);
        objc_release(v16);
LABEL_22:
        v25 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
        -[DLWProxyStream parsePipelineRequestWithData:result:](self, "parsePipelineRequestWithData:result:", v6, v25);
        objc_release(v25);
        goto LABEL_26;
      }
    }
    else
    {
      objc_release(v10);
    }
    v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastHost](self, "lastHost"));
    if ( v17 )
    {
      v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastHost](self, "lastHost"));
      v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
      if ( ((unsigned int)-[NSNumber isEqualToString:](v3, "isEqualToString:", v4) & 1) == 0 )
      {
        objc_release(v4);
        objc_release(v3);
        objc_release(v17);
        goto LABEL_25;
      }
      if ( !-[DLWScriptStream lastPort](self, "lastPort") )
      {
        objc_release(v4);
        objc_release(v3);
        objc_release(v17);
        goto LABEL_20;
      }
    }
    else if ( !-[DLWScriptStream lastPort](self, "lastPort") )
    {
      goto LABEL_20;
    }
    v18 = -[DLWScriptStream lastPort](self, "lastPort");
    v19 = -[DLWScriptStream port](self, "port");
    if ( v17 )
    {
      objc_release(v4);
      objc_release(v3);
      objc_release(v17);
    }
    if ( v18 == v19 )
    {
LABEL_20:
      v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastUrl](self, "lastUrl"));
      if ( !v20
        || (v21 = v20,
            v22 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastUrl](self, "lastUrl")),
            v23 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url")),
            v24 = -[NSString isEqualToString:](v22, "isEqualToString:", v23),
            objc_release(v23),
            objc_release(v22),
            objc_release(v21),
            (v24 & 1) == 0) )
      {
        objc_initWeak(&location, self);
        v26[0] = _NSConcreteStackBlock;
        v26[1] = 3254779904LL;
        v26[2] = sub_1001973A4;
        v26[3] = &unk_10071D508;
        objc_copyWeak(&v28, &location);
        v27 = objc_retain(v6);
        -[DLWScriptStream asyncMatchRuleWithBlock:](self, "asyncMatchRuleWithBlock:", v26);
        objc_release(v27);
        objc_destroyWeak(&v28);
        objc_destroyWeak(&location);
        goto LABEL_26;
      }
      goto LABEL_22;
    }
LABEL_25:
    -[DLWProxyStream backendCloseSocket](self, "backendCloseSocket");
    -[DLWProxyStream lookupWithPendingData:](self, "lookupWithPendingData:", v6);
    goto LABEL_26;
  }
  if ( (-[DLWProxyStream features](self, "features") & 2) != 0 && -[DLWBaseStream type](self, "type") == 2 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream requestUrlString](self, "requestUrlString"));
    -[DLWScriptStream setUrl:](self, "setUrl:", v7);
    objc_release(v7);
    goto LABEL_5;
  }
  -[DLWProxyStream backendCloseSocket](self, "backendCloseSocket");
  -[DLWProxyStream parseDirectRequest:](self, "parseDirectRequest:", v6);
LABEL_26:
  objc_release(v6);
}
