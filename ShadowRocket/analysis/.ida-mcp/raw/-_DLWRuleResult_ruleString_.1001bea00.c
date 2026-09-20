// -[DLWRuleResult ruleString] @ 0x1001bea00
id __cdecl -[DLWRuleResult ruleString](DLWRuleResult *self, SEL a2)
{
  unsigned __int64 v3; // x0
  __CFString *v4; // x20
  int v5; // w24
  __CFString *v6; // x23
  char v7; // w8
  __CFString *v8; // x19
  unsigned __int64 v9; // x22
  unsigned int v10; // w8
  const __CFString *v11; // x10
  __CFString *v12; // x22
  NSString *name; // x0
  __CFString *v14; // x0
  DLWServer *server; // x0
  NSString *v16; // x0
  NSString *v17; // x22
  NSString *v18; // x0
  NSString *v19; // x0
  NSString *v20; // x23
  NSString *v21; // x0
  NSString *v22; // x21
  NSString *v23; // x24
  __int64 v25; // [xsp+18h] [xbp-48h]

  v3 = -[DLWRuleResult value](self, "value");
  v4 = (__CFString *)v3;
  v5 = v3 & 0xF;
  if ( (v3 & 0x10) != 0 )
    LODWORD(v6) = 63;
  else
    LODWORD(v6) = 15;
  v7 = 6;
  if ( (v3 & 0x10) == 0 )
    v7 = 4;
  v8 = &stru_100735290;
  if ( v5 != 11 )
  {
    v9 = HIDWORD(v3);
    v10 = BYTE1(v3) >> v7;
    v11 = CFSTR(",requires-resolve");
    if ( v10 <= 2 )
      v11 = &stru_100735290;
    if ( v10 == 2 )
      v11 = CFSTR(",no-resolve");
    if ( v10 == 1 )
      v8 = CFSTR(",force-remote-dns");
    else
      v8 = (__CFString *)v11;
    if ( (v3 & 0x100000000LL) != 0 )
      v8 = objc_retainAutoreleasedReturnValue(-[__CFString stringByAppendingString:](v8, "stringByAppendingString:", CFSTR(",extended-matching")));
    if ( (v9 & 2) != 0 )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[__CFString stringByAppendingString:](v8, "stringByAppendingString:", CFSTR(",pre-matching")));
      objc_release(v8);
      v8 = v12;
    }
  }
  while ( 2 )
  {
    if ( -[DLWRuleResult isTailscale](self, "isTailscale") )
    {
      v4 = CFSTR("TAILSCALE");
    }
    else
    {
      name = self->_name;
      if ( name )
      {
        if ( self->_group )
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(self->_group, "name"));
        else
          v14 = objc_retain(name);
        v4 = v14;
        server = self->_server;
        if ( server )
          v16 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](server, "localizedDescription"));
        else
          v16 = objc_retain(self->_name);
        v17 = v16;
        if ( !-[NSString isEqualToString:](v16, "isEqualToString:", v4) )
        {
          if ( -[__CFString length](v8, "length") )
            v18 = objc_retainAutoreleasedReturnValue(-[__CFString stringByAppendingFormat:](v8, "stringByAppendingFormat:", CFSTR(" # %@"), v17));
          else
            v18 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR(" # %@"), v17));
          v6 = (__CFString *)v18;
          objc_release(v8);
          v8 = v6;
        }
        objc_release(v17);
      }
      else if ( ((unsigned __int8)v4 & 0x20) != 0 )
      {
        v4 = (__CFString *)objc_retainAutoreleasedReturnValue(
                             -[DLWRuleResult rejectPolicyWithOption:](
                               self,
                               "rejectPolicyWithOption:",
                               (unsigned int)v6 & (unsigned int)((unsigned __int64)v4 >> 8)));
      }
      else if ( ((unsigned __int8)v4 & 0x10) != 0 )
      {
        v4 = CFSTR("PROXY");
      }
      else
      {
        v4 = CFSTR("DIRECT");
      }
    }
    switch ( v5 )
    {
      case 0:
        v19 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult url](self, "url"));
        v20 = v19;
        if ( v19 )
        {
          v21 = +[NSString stringWithFormat:](
                  &OBJC_CLASS___NSString,
                  "stringWithFormat:",
                  CFSTR("REQUEST,%@,%@%@"),
                  v19,
                  v4,
                  v8,
                  v25);
LABEL_47:
          v22 = objc_retainAutoreleasedReturnValue(v21);
        }
        else
        {
          v23 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult query](self, "query"));
          v22 = objc_retainAutoreleasedReturnValue(
                  +[NSString stringWithFormat:](
                    &OBJC_CLASS___NSString,
                    "stringWithFormat:",
                    CFSTR("REQUEST,%@,%@%@"),
                    v23,
                    v4,
                    v8));
          objc_release(v23);
        }
        objc_release(v20);
        objc_release(v8);
        objc_release(v4);
        return objc_autoreleaseReturnValue(v22);
      case 1:
        v20 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult query](self, "query"));
        v21 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("DOMAIN,%@,%@%@"),
                v20,
                v4,
                v8,
                v25);
        goto LABEL_47;
      case 2:
        v20 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult query](self, "query"));
        v21 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("DOMAIN-SUFFIX,%@,%@%@"),
                v20,
                v4,
                v8,
                v25);
        goto LABEL_47;
      case 3:
        v20 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult query](self, "query"));
        v21 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("DOMAIN-KEYWORD,%@,%@%@"),
                v20,
                v4,
                v8,
                v25);
        goto LABEL_47;
      case 4:
        v20 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult query](self, "query"));
        v21 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("USER-AGENT,%@,%@%@"),
                v20,
                v4,
                v8,
                v25);
        goto LABEL_47;
      case 5:
        v20 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult query](self, "query"));
        v21 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("GEOIP,%@,%@%@"),
                v20,
                v4,
                v8,
                v25);
        goto LABEL_47;
      case 6:
        v20 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult query](self, "query"));
        v21 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("IP-CIDR,%@/%d,%@%@"),
                v20,
                -[DLWRuleResult cidr](self, "cidr"),
                v4,
                v8);
        goto LABEL_47;
      default:
        continue;
    }
  }
}
