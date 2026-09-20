// -[DLWStreamRelaySocket connectToHost:port:] @ 0x1000fa144
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWStreamRelaySocket connectToHost:port:](
        DLWStreamRelaySocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4)
{
  __int64 v4; // x22
  id v6; // x19
  DLWServer *v7; // x21
  DLWBackend *v8; // x21
  DLWServer *v9; // x23
  id v10; // x21
  DLWLogger *v11; // x21
  NSString *v12; // x22
  DLWServer *v13; // x23
  id v14; // x24
  DLWRuleManager *v15; // x24
  id v16; // x23
  DLWLogger *v17; // x24
  NSString *v18; // x25
  id v19; // x24
  DLWStreamRelaySocket *v20; // x20
  DLWDNSTunnel *v21; // x24
  OS_dispatch_queue *v22; // x25
  DLWStreamRelaySocket *v23; // x20
  _QWORD v24[4]; // [xsp+20h] [xbp-80h] BYREF
  id v25; // [xsp+40h] [xbp-60h]
  id v26; // [xsp+48h] [xbp-58h]
  id v27; // [xsp+50h] [xbp-50h]
  __int16 v28; // [xsp+58h] [xbp-48h]

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
  objc_release(v7);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
    objc_release(v8);
    if ( v8 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWServer last](v9, "last"));
      objc_release(v9);
      if ( (unsigned int)objc_msgSend(v10, "shouldCloseOnChainMissing") )
      {
        -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose");
        -[DLWStreamRelaySocket close](self, "close");
      }
      else
      {
        v15 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v15, "resolvePtrWithDomain:", v6));
        objc_release(v15);
        if ( v16 )
        {
          if ( byte_100804E10 == 1 )
          {
            v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v18 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
            -[DLWLogger log:format:](
              v17,
              "log:format:",
              3,
              CFSTR("stream relay socket <%@> config resolve host => %@ ptr => %@"),
              v18,
              v6,
              v16);
            objc_release(v18);
            objc_release(v17);
          }
          v19 = objc_retain(v16);
          objc_release(v6);
          v6 = v19;
        }
        if ( (unsigned int)objc_msgSend(v10, "supportsIPOnly") && !(unsigned int)objc_msgSend(v6, "maybeIpAddress") )
        {
          v20 = objc_retain(self);
          v21 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
          v22 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](v20, "queue"));
          v24[0] = _NSConcreteStackBlock;
          v24[1] = 3254779904LL;
          v24[2] = sub_1000FA4B4;
          v24[3] = &unk_10071B870;
          v25 = v20;
          v26 = objc_retain(v6);
          v28 = v4;
          v27 = objc_retain(v10);
          v23 = objc_retain(v20);
          -[DLWDNSTunnel lookup:queue:block:](v21, "lookup:queue:block:", v26, v22, v24);
          objc_release(v22);
          objc_release(v21);
          objc_release(v27);
          objc_release(v26);
          objc_release(v25);
          objc_release(v23);
        }
        else
        {
          -[DLWStreamRelaySocket connectToHost:port:server:](self, "connectToHost:port:server:", v6, v4, v10);
        }
        objc_release(v16);
      }
      objc_release(v10);
    }
    else
    {
      if ( byte_100804E10 == 1 )
      {
        v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v12 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
        v13 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
        v14 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v13, "localizedDescription"));
        -[DLWLogger log:format:](
          v11,
          "log:format:",
          1,
          CFSTR("stream relay socket <%@> backend unavailable => %@"),
          v12,
          v14);
        objc_release(v14);
        objc_release(v13);
        objc_release(v12);
        objc_release(v11);
      }
      -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose");
      -[DLWStreamRelaySocket close](self, "close");
    }
  }
  else
  {
    -[DLWRelaySocket lookupHost:port:](self, "lookupHost:port:", v6, v4);
  }
  objc_release(v6);
}
