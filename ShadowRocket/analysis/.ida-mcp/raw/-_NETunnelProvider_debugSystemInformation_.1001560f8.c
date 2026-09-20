// -[NETunnelProvider debugSystemInformation] @ 0x1001560f8 size=0x204
void __cdecl -[NETunnelProvider debugSystemInformation](NETunnelProvider *self, SEL a2)
{
  NSBundle *v3; // x21
  id v4; // x19
  DLWLogger *v5; // x21
  __int64 v6; // x21
  size_t v7; // x0
  __int64 v8; // x24
  DLWLogger *v9; // x21
  DLWLogger *v10; // x21
  DLWLogger *v11; // x20
  NSProcessInfo *v12; // x21
  NSString *v13; // x22
  mach_msg_type_number_t task_info_outCnt; // [xsp+8h] [xbp-1B8h] BYREF
  integer_t task_info_out[36]; // [xsp+Ch] [xbp-1B4h] BYREF
  __int64 v16; // [xsp+9Ch] [xbp-124h]

  v3 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSBundle objectForInfoDictionaryKey:](v3, "objectForInfoDictionaryKey:", CFSTR("CFBundleVersion")));
  objc_release(v3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("system initialized, build => %@"), v4);
    objc_release(v5);
  }
  task_info_outCnt = 93;
  if ( !task_info(mach_task_self_, 0x16u, task_info_out, &task_info_outCnt) )
  {
    v6 = v16;
    v7 = os_proc_available_memory();
    if ( byte_100804E10 == 1 )
    {
      v8 = (unsigned int)(int)(vcvtd_n_f64_u64(v7 + v6, 0xAu) * 0.0009765625);
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v9, "log:format:", 3, CFSTR("system memory limit => %d MB"), v8);
      objc_release(v9);
    }
  }
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v10,
      "log:format:",
      3,
      CFSTR("system jailbroken => %d"),
      -[NETunnelProvider isJailbroken](self, "isJailbroken"));
    objc_release(v10);
    if ( (byte_100804E10 & 1) != 0 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v12 = objc_retainAutoreleasedReturnValue(+[NSProcessInfo processInfo](&OBJC_CLASS___NSProcessInfo, "processInfo"));
      v13 = objc_retainAutoreleasedReturnValue(-[NSProcessInfo operatingSystemVersionString](v12, "operatingSystemVersionString"));
      -[DLWLogger log:format:](v11, "log:format:", 3, CFSTR("system version => %@"), v13);
      objc_release(v13);
      objc_release(v12);
      objc_release(v11);
    }
  }
  objc_release(v4);
}