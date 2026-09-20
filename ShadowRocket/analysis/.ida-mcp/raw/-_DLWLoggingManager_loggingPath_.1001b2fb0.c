// -[DLWLoggingManager loggingPath] @ 0x1001b2fb0
id __cdecl -[DLWLoggingManager loggingPath](DLWLoggingManager *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x20
  id v5; // x19
  void *v6; // x21
  timeval v8; // [xsp+38h] [xbp-68h] BYREF
  tm v9; // [xsp+48h] [xbp-58h] BYREF

  gettimeofday(&v8, 0);
  localtime_r(&v8.tv_sec, &v9);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWLoggingManager type](self, "type"));
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("%@-%04d-%02d-%02d-%02d%02d%02d.db"),
           v3,
           (unsigned int)(v9.tm_year + 1900),
           (unsigned int)(v9.tm_mon + 1),
           (unsigned int)v9.tm_mday,
           (unsigned int)v9.tm_hour,
           (unsigned int)v9.tm_min,
           (unsigned int)v9.tm_sec));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(+[DLWPathManager loggingDirectory](&OBJC_CLASS___DLWPathManager, "loggingDirectory"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "stringByAppendingPathComponent:", v4));
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
