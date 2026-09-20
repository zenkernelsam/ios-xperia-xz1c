// -[DLWTestStream testDirect] @ 0x1000520f8
void __cdecl -[DLWTestStream testDirect](DLWTestStream *self, SEL a2)
{
  NSURL *v3; // x19
  NSNumber *v4; // x22
  NSURL *v5; // x23
  NSNumber *v6; // x24
  unsigned __int16 v7; // w21
  NSURL *v8; // x22
  NSString *v9; // x19
  NSNumber *v10; // x22
  NSString *v11; // x23
  NSString *v12; // x21
  DLWRuleManager *v13; // x22
  id v14; // x21
  DLWLogger *v15; // x22
  NSString *v16; // x23
  NSString *v17; // x22
  DLWSocketAddress *v18; // x22
  DLWLogger *v19; // x23
  NSString *v20; // x24
  DLWDNSTunnel *v21; // x23
  OS_dispatch_queue *v22; // x20
  _QWORD v23[4]; // [xsp+20h] [xbp-60h] BYREF
  id v24; // [xsp+40h] [xbp-40h] BYREF
  id location; // [xsp+48h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTestStream URL](self, "URL"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSURL port](v3, "port"));
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTestStream URL](self, "URL"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSURL port](v5, "port"));
    v7 = (unsigned __int16)-[NSNumber intValue](v6, "intValue");
    objc_release(v6);
    objc_release(v5);
  }
  else
  {
    v7 = 80;
  }
  objc_release(v4);
  objc_release(v3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTestStream URL](self, "URL"));
  v9 = objc_retainAutoreleasedReturnValue(-[NSURL host](v8, "host"));
  objc_release(v8);
  -[DLWTestStream setHost:](self, "setHost:", v9);
  -[DLWTestStream setPort:](self, "setPort:", v7);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWTestStream uuid](self, "uuid"));
  v11 = objc_retainAutoreleasedReturnValue(-[DLWTestStream host](self, "host"));
  v12 = objc_retainAutoreleasedReturnValue(
          +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("test stream <%@> %@:%hu type => direct"),
            v10,
            v11,
            -[DLWTestStream port](self, "port")));
  -[DLWTestStream setInfo:](self, "setInfo:", v12);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  v13 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v14 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v13, "resolvePtrWithDomain:", v9));
  objc_release(v13);
  if ( v14 )
  {
    if ( byte_100804E10 == 1 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v16 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
      -[DLWLogger log:format:](v15, "log:format:", 0, CFSTR("%@ config resolve host => %@ ptr => %@"), v16, v9, v14);
      objc_release(v16);
      objc_release(v15);
    }
    v17 = (NSString *)objc_retain(v14);
    objc_release(v9);
    v9 = v17;
  }
  v18 = objc_retainAutoreleasedReturnValue(
          +[DLWSocketAddress addressWithHost:port:](
            &OBJC_CLASS___DLWSocketAddress,
            "addressWithHost:port:",
            v9,
            -[DLWTestStream port](self, "port")));
  if ( v18 )
  {
    -[DLWTestStream startWithAddress:](self, "startWithAddress:", v18);
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v20 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
      -[DLWLogger log:format:](v19, "log:format:", 0, CFSTR("%@ start to test => direct"), v20);
      objc_release(v20);
      objc_release(v19);
    }
    objc_initWeak(&location, self);
    v21 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
    v23[0] = _NSConcreteStackBlock;
    v23[1] = 3254779904LL;
    v23[2] = sub_1000524AC;
    v23[3] = &unk_100719210;
    objc_copyWeak(&v24, &location);
    -[DLWDNSTunnel lookup:options:queue:block:](v21, "lookup:options:queue:block:", v9, 4, v22, v23);
    objc_release(v22);
    objc_release(v21);
    objc_destroyWeak(&v24);
    objc_destroyWeak(&location);
  }
  objc_release(v18);
  objc_release(v14);
  objc_release(v9);
}
