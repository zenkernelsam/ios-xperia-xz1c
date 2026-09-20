// -[DLWTcpStream startWithDomain:] @ 0x10017fac0
void __cdecl -[DLWTcpStream startWithDomain:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x20
  DLWRuleManager *v5; // x21
  unsigned __int8 v6; // w22
  int v7; // w8
  DLWRuleManager *v8; // x21
  unsigned __int8 v9; // w22

  v4 = objc_retain(a3);
  if ( !v4 )
  {
    if ( (-[DLWBaseStream flags](self, "flags") & 0x400) != 0 )
      goto LABEL_14;
    goto LABEL_13;
  }
  -[DLWScriptStream setDomain:](self, "setDomain:", v4);
  if ( (-[DLWBaseStream flags](self, "flags") & 0x400) == 0 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v6 = -[DLWRuleManager mitmDecryptWithHost:port:](
           v5,
           "mitmDecryptWithHost:port:",
           v4,
           -[DLWScriptStream port](self, "port"));
    objc_release(v5);
    -[DLWTcpStream setMatchHost:](self, "setMatchHost:", v4);
    if ( (v6 & 1) != 0 )
    {
      v7 = 1;
    }
    else
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      v9 = -[DLWRuleManager httpMatchWithHost:port:](
             v8,
             "httpMatchWithHost:port:",
             v4,
             -[DLWScriptStream port](self, "port"));
      objc_release(v8);
      if ( (v9 & 1) != 0 )
      {
        v7 = 3;
      }
      else
      {
        if ( -[DLWScriptStream port](self, "port") != 80 && -[DLWScriptStream port](self, "port") != 8080 )
          goto LABEL_13;
        v7 = 2;
      }
    }
    self->matchType = v7;
LABEL_13:
    -[DLWTcpStream startTimer](self, "startTimer");
  }
LABEL_14:
  objc_release(v4);
}
