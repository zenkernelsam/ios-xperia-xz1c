// -[DLWScriptStream closeRemoteSocket:withError:] @ 0x10011e92c
void __cdecl -[DLWScriptStream closeRemoteSocket:withError:](DLWScriptStream *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  DLWChainSocket *v8; // x22
  DLWBackend *v9; // x23
  DLWBackend *v10; // x24
  DLWPolicyFeedback *v11; // x23
  void *v12; // x24
  unsigned __int8 v13; // w25
  DLWBackend *v14; // x0
  DLWBackend *v15; // x24
  DLWBackend *v16; // x25
  unsigned int v17; // w26
  DLWRuleResult *v18; // x23
  unsigned int v19; // w24
  DLWRuleResult *v20; // x23
  DLWPolicyFeedback *v21; // x23
  DLWRuleResult *v22; // x25
  DLWLogger *v23; // x23
  const __CFString *v24; // x25
  NSNumber *v25; // x24
  OS_dispatch_queue *v26; // x23
  OS_dispatch_queue *v27; // x23
  _QWORD block[4]; // [xsp+18h] [xbp-68h] BYREF
  id v29; // [xsp+38h] [xbp-48h]

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  if ( !-[DLWChainSocket removeSocket:](v8, "removeSocket:", v6) )
    goto LABEL_33;
  if ( v7 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    objc_release(v9);
    if ( v9 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend policyFeedback](v10, "policyFeedback"));
    }
    else
    {
      v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
      v19 = -[DLWRuleResult isDirect](v18, "isDirect");
      objc_release(v18);
      if ( !v19 )
        goto LABEL_17;
      v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
      v10 = (DLWBackend *)objc_retainAutoreleasedReturnValue(-[DLWRuleResult group](v20, "group"));
      objc_release(v20);
      if ( v10
        && (unsigned int)-[DLWBackend conformsToProtocol:](
                           v10,
                           "conformsToProtocol:",
                           &OBJC_PROTOCOL___DLWGroupProtocol) )
      {
        v21 = objc_alloc(&OBJC_CLASS___DLWPolicyFeedback);
        v22 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
        v11 = -[DLWPolicyFeedback initWithResult:](v21, "initWithResult:", v22);
        objc_release(v22);
      }
      else
      {
        v11 = 0;
      }
    }
    objc_release(v10);
    if ( v11 )
    {
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "domain"));
      v13 = (unsigned __int8)objc_msgSend(v12, "isEqualToString:", CFSTR("GCDAsyncSocketErrorDomain"));
      objc_release(v12);
      if ( (v13 & 1) != 0 )
      {
        if ( objc_msgSend(v7, "code") == (void *)7 )
        {
          if ( -[DLWChainSocket supportsMux](v8, "supportsMux") )
            goto LABEL_12;
          v14 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
          if ( !v14
            || (v15 = v14,
                v16 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend")),
                v17 = -[DLWBackend backendHasFailed](v16, "backendHasFailed"),
                objc_release(v16),
                objc_release(v15),
                !v17) )
          {
            if ( (-[DLWBaseStream flags](self, "flags") & 0x200) == 0 )
            {
LABEL_27:
              objc_release(v11);
              goto LABEL_28;
            }
LABEL_12:
            -[DLWPolicyFeedback success](v11, "success");
            goto LABEL_27;
          }
        }
        else if ( objc_msgSend(v7, "code") != (void *)3 && !(unsigned int)objc_msgSend(v6, "isDisconnected") )
        {
          goto LABEL_27;
        }
      }
      -[DLWPolicyFeedback fallback](v11, "fallback");
      goto LABEL_27;
    }
LABEL_17:
    if ( byte_100804E10 == 1 )
    {
      v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
        v24 = CFSTR("tcp");
      else
        v24 = CFSTR("proxy");
      v25 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](v23, "log:format:", 3, CFSTR("%@ stream <%@> no policy feedback"), v24, v25);
      objc_release(v25);
      objc_release(v23);
    }
    v11 = 0;
    goto LABEL_27;
  }
LABEL_28:
  -[DLWChainSocket setDelegate:](v8, "setDelegate:", 0);
  -[DLWBaseStream setRemote:](self, "setRemote:", 0);
  v26 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
  objc_release(v26);
  if ( v26 )
  {
    v27 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10011ECE4;
    block[3] = &unk_100718448;
    v29 = objc_retain(v8);
    dispatch_async((dispatch_queue_t)v27, block);
    objc_release(v27);
    objc_release(v29);
  }
  else
  {
    -[DLWChainSocket teardown](v8, "teardown");
  }
  if ( -[DLWScriptStream shouldCloseAfterRemoteSocketClosed](self, "shouldCloseAfterRemoteSocketClosed") )
    -[DLWScriptStream close](self, "close");
LABEL_33:
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
}
