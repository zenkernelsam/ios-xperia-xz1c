// -[DLWGroupTester _applyInterimResultIfNeeded:notifyProxy:] @ 0x100167528
void __cdecl -[DLWGroupTester _applyInterimResultIfNeeded:notifyProxy:](DLWGroupTester *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w23
  id v6; // x19
  DLWGroup *v7; // x20
  DLWPolicyGroup *v8; // x0
  DLWPolicyGroup *v9; // x21
  id v10; // x24
  void *v11; // x25
  void *v12; // x26
  void *v13; // x25
  void *v14; // x25
  void *v15; // x26
  DLWLogger *v16; // x25
  id v17; // x26
  NSString *v18; // x27
  void *v19; // x22

  v4 = a4;
  v6 = objc_retain(a3);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester group](self, "group"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](self, "policyGroup"));
    v9 = v8;
    if ( !v8 || !-[DLWPolicyGroup isFallback](v8, "isFallback") )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester currentKey](self, "currentKey"));
      if ( !-[DLWGroupTester _hasPendingCurrentKey:](self, "_hasPendingCurrentKey:", v10) )
      {
        if ( !v9
          || (v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "title")),
              v12 = objc_msgSend(v11, "length"),
              objc_release(v11),
              v12) )
        {
          if ( -[DLWGroupTester _needsUpdatePolicyWithWinner:currentKey:](
                 self,
                 "_needsUpdatePolicyWithWinner:currentKey:",
                 v6,
                 v10) )
          {
            v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uuid"));
            -[DLWGroupTester setLastServerId:](self, "setLastServerId:", v13);
            objc_release(v13);
            v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "title"));
            if ( v14 )
            {
              -[DLWGroupTester setLastPolicy:](self, "setLastPolicy:", v14);
            }
            else
            {
              v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uuid"));
              -[DLWGroupTester setLastPolicy:](self, "setLastPolicy:", v15);
              objc_release(v15);
            }
            objc_release(v14);
            if ( byte_100804E10 == 1 )
            {
              v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v17 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](self, "logDescription"));
              v18 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](self, "lastPolicy"));
              -[DLWLogger log:format:](v16, "log:format:", 3, CFSTR("group tester <%@> interim policy => %@"), v17, v18);
              objc_release(v18);
              objc_release(v17);
              objc_release(v16);
            }
            if ( v4 && -[DLWGroupTester isProxyPolicy](self, "isProxyPolicy") )
            {
              v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uuid"));
              sub_100167310();
              objc_release(v19);
            }
          }
        }
      }
      objc_release(v10);
    }
    objc_release(v9);
    objc_release(v7);
  }
  objc_release(v6);
}
