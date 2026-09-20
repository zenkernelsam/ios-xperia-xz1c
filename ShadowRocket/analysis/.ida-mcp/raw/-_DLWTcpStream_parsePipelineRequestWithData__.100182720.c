// -[DLWTcpStream parsePipelineRequestWithData:] @ 0x100182720
void __cdecl -[DLWTcpStream parsePipelineRequestWithData:](DLWTcpStream *self, SEL a2, id a3)
{
  NSNumber *v3; // x22
  DLWRuleResult *v4; // x23
  id v6; // x19
  DLWLogger *v7; // x21
  NSString *v8; // x24
  DLWRuleResult *v9; // x21
  DLWRegexRule *v10; // x0
  DLWRegexRule *v11; // x24
  NSString *v12; // x25
  NSString *v13; // x26
  unsigned int v14; // w27
  NSString *v15; // x21
  NSString *v16; // x21
  unsigned int v17; // w24
  unsigned int v18; // w25
  NSString *v19; // x0
  NSString *v20; // x21
  NSString *v21; // x22
  NSString *v22; // x23
  unsigned __int8 v23; // w24
  DLWRuleResult *v24; // x21
  DLWRuleResult *v25; // x0
  DLWTcpStream *v26; // x20
  DLWTcpStream *v27; // x20
  id v28; // x0
  DLWTcpStream *v29; // x20
  _QWORD v30[4]; // [xsp+20h] [xbp-B0h] BYREF
  DLWTcpStream *v31; // [xsp+40h] [xbp-90h]
  id v32; // [xsp+48h] [xbp-88h]
  _QWORD v33[4]; // [xsp+50h] [xbp-80h] BYREF
  id v34; // [xsp+70h] [xbp-60h]
  id v35; // [xsp+78h] [xbp-58h]

  v6 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastUrl](self, "lastUrl"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
    -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("tcp stream <%@> http pipeline %@ => %@"), v3, v4, v8);
    objc_release(v8);
    objc_release(v4);
    objc_release(v3);
    objc_release(v7);
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult regex](v9, "regex"));
  if ( !v10 )
  {
    objc_release(v9);
LABEL_7:
    v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastHost](self, "lastHost"));
    if ( v16 )
    {
      v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastHost](self, "lastHost"));
      v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
      if ( ((unsigned int)-[NSNumber isEqualToString:](v3, "isEqualToString:", v4) & 1) == 0 )
      {
        objc_release(v4);
        objc_release(v3);
        objc_release(v16);
        goto LABEL_20;
      }
      if ( !-[DLWScriptStream lastPort](self, "lastPort") )
      {
        objc_release(v4);
        objc_release(v3);
        objc_release(v16);
        goto LABEL_15;
      }
    }
    else if ( !-[DLWScriptStream lastPort](self, "lastPort") )
    {
LABEL_15:
      v19 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastUrl](self, "lastUrl"));
      if ( v19 )
      {
        v20 = v19;
        v21 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastUrl](self, "lastUrl"));
        v22 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
        v23 = -[NSString isEqualToString:](v21, "isEqualToString:", v22);
        objc_release(v22);
        objc_release(v21);
        objc_release(v20);
        if ( (v23 & 1) != 0 )
          goto LABEL_17;
      }
      v26 = objc_retain(self);
      -[DLWBaseStream setFlags:](v26, "setFlags:", -[DLWBaseStream flags](v26, "flags") | 0x10000000);
      v30[0] = _NSConcreteStackBlock;
      v30[1] = 3254779904LL;
      v30[2] = sub_100182BC8;
      v30[3] = &unk_10071D1A0;
      v31 = v26;
      v32 = objc_retain(v6);
      v27 = objc_retain(v26);
      -[DLWScriptStream asyncMatchRuleWithBlock:](v27, "asyncMatchRuleWithBlock:", v30);
      objc_release(v32);
      v28 = v31;
LABEL_21:
      objc_release(v28);
      v25 = (DLWRuleResult *)v27;
      goto LABEL_22;
    }
    v17 = -[DLWScriptStream lastPort](self, "lastPort");
    v18 = -[DLWScriptStream port](self, "port");
    if ( v16 )
    {
      objc_release(v4);
      objc_release(v3);
      objc_release(v16);
    }
    if ( v17 == v18 )
      goto LABEL_15;
LABEL_20:
    v29 = objc_retain(self);
    -[DLWBaseStream setFlags:](v29, "setFlags:", -[DLWBaseStream flags](v29, "flags") | 0x10000000);
    v33[0] = _NSConcreteStackBlock;
    v33[1] = 3254779904LL;
    v33[2] = sub_100182B74;
    v33[3] = &unk_10071D1A0;
    v34 = v29;
    v35 = objc_retain(v6);
    v27 = objc_retain(v29);
    -[DLWScriptStream asyncMatchRuleWithBlock:](v27, "asyncMatchRuleWithBlock:", v33);
    objc_release(v35);
    v28 = v34;
    goto LABEL_21;
  }
  v3 = (NSNumber *)v10;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
  v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult regex](v4, "regex"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule url](v11, "url"));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
  v14 = -[NSString isEqualToString:](v12, "isEqualToString:", v13);
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  objc_release(v4);
  objc_release(v3);
  objc_release(v9);
  if ( !v14 )
    goto LABEL_7;
  v15 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastUrl](self, "lastUrl"));
  -[DLWScriptStream setUrl:](self, "setUrl:", v15);
  objc_release(v15);
LABEL_17:
  v24 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
  -[DLWTcpStream parsePipelineRequestWithData:result:](self, "parsePipelineRequestWithData:result:", v6, v24);
  v25 = v24;
LABEL_22:
  objc_release(v25);
  objc_release(v6);
}
