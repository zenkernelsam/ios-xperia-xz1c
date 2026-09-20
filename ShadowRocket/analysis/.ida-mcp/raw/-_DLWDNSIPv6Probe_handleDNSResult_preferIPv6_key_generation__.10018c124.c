// -[DLWDNSIPv6Probe handleDNSResult:preferIPv6:key:generation:] @ 0x10018c124
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDNSIPv6Probe handleDNSResult:preferIPv6:key:generation:](
        DLWDNSIPv6Probe *self,
        SEL a2,
        id a3,
        bool a4,
        id a5,
        unsigned __int64 a6)
{
  _BOOL8 v8; // x23
  id v10; // x19
  id v11; // x20
  void *v12; // x23
  DLWLogger *v13; // x24
  NSObject *v14; // x24
  DLWLogger *v15; // x23
  _QWORD block[5]; // [xsp+10h] [xbp-70h] BYREF
  id v17; // [xsp+38h] [xbp-48h]
  id v18; // [xsp+40h] [xbp-40h]
  unsigned __int64 v19; // [xsp+48h] [xbp-38h]

  v8 = a4;
  v10 = objc_retain(a3);
  v11 = objc_retain(a5);
  if ( -[DLWDNSIPv6Probe isCurrentProbeWithKey:generation:](self, "isCurrentProbeWithKey:generation:", v11, a6) )
  {
    if ( v10 )
    {
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "preferredIpWithIPv6:", v8));
      if ( byte_100804E10 == 1 )
      {
        v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("dns tunnel test ipv6 ip => %@"), v12);
        objc_release(v13);
      }
      if ( ((unsigned int)objc_msgSend(v12, "containsString:", CFSTR(":")) & 1) != 0 )
      {
        v14 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
        block[0] = _NSConcreteStackBlock;
        block[1] = 3254779904LL;
        block[2] = sub_10018C318;
        block[3] = &unk_1007188F0;
        block[4] = self;
        v17 = objc_retain(v12);
        v18 = objc_retain(v11);
        v19 = a6;
        dispatch_async(v14, block);
        objc_release(v14);
        objc_release(v18);
        objc_release(v17);
      }
      else
      {
        -[DLWDNSIPv6Probe finishProbeWithKey:generation:enabled:](
          self,
          "finishProbeWithKey:generation:enabled:",
          v11,
          a6,
          0);
      }
      objc_release(v12);
    }
    else
    {
      if ( byte_100804E10 == 1 )
      {
        v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v15, "log:format:", 3, CFSTR("dns tunnel test ipv6 can not resolve"));
        objc_release(v15);
      }
      -[DLWDNSIPv6Probe finishProbeWithKey:generation:enabled:](
        self,
        "finishProbeWithKey:generation:enabled:",
        v11,
        a6,
        0);
    }
  }
  objc_release(v11);
  objc_release(v10);
}
