// -[DLWGroupTester _next] @ 0x100164438
void __cdecl -[DLWGroupTester _next](DLWGroupTester *self, SEL a2)
{
  DLWGroup *v3; // x19
  NSString *v4; // x19
  id v5; // x21
  DLWLogger *v6; // x21
  id v7; // x22
  NSString *v8; // x20
  DLWPolicyGroup *v9; // x19
  id v10; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester group](self, "group"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastServerId](self, "lastServerId"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester _lookupNextServerId:](self, "_lookupNextServerId:", v4));
    -[DLWGroupTester setLastServerId:](self, "setLastServerId:", v5);
    objc_release(v5);
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](self, "logDescription"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastServerId](self, "lastServerId"));
      -[DLWLogger log:format:](
        v6,
        "log:format:",
        3,
        CFSTR("group tester <%@> change group server id %@ => %@"),
        v7,
        v4,
        v8);
LABEL_7:
      objc_release(v8);
      objc_release(v7);
      objc_release(v6);
    }
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](self, "policyGroup"));
    objc_release(v9);
    if ( !v9 )
      return;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](self, "lastPolicy"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester _lookupNextPolicy:](self, "_lookupNextPolicy:", v4));
    -[DLWGroupTester setLastPolicy:](self, "setLastPolicy:", v10);
    objc_release(v10);
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester logDescription](self, "logDescription"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](self, "lastPolicy"));
      -[DLWLogger log:format:](
        v6,
        "log:format:",
        3,
        CFSTR("group tester <%@> change group server name %@ => %@"),
        v7,
        v4,
        v8);
      goto LABEL_7;
    }
  }
  objc_release(v4);
}
