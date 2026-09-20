// -[DLWLogger _setupLogFile] @ 0x100156828
void __cdecl -[DLWLogger _setupLogFile](DLWLogger *self, SEL a2)
{
  NSString *v3; // x20
  id v4; // x21
  NSFileManager *v5; // x22
  unsigned __int8 v6; // w23
  NSFileManager *v7; // x23
  unsigned __int8 v8; // w24
  id v9; // x22
  NSString *v10; // x0
  NSString *logFilePath; // x8
  id v12; // [xsp+40h] [xbp-80h] BYREF
  timeval v13; // [xsp+48h] [xbp-78h] BYREF
  tm v14; // [xsp+58h] [xbp-68h] BYREF

  gettimeofday(&v13, 0);
  localtime_r(&v13.tv_sec, &v14);
  v3 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("%@%04d%02d%02d%02d%02d%02d.%@"),
           CFSTR("PacketTunnel-"),
           (unsigned int)(v14.tm_year + 1900),
           (unsigned int)(v14.tm_mon + 1),
           (unsigned int)v14.tm_mday,
           (unsigned int)v14.tm_hour,
           (unsigned int)v14.tm_min,
           (unsigned int)v14.tm_sec,
           CFSTR("log")));
  v4 = objc_retainAutoreleasedReturnValue(+[DLWPathManager packetTunnelLogsDirectory](&OBJC_CLASS___DLWPathManager, "packetTunnelLogsDirectory"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v6 = -[NSFileManager fileExistsAtPath:isDirectory:](v5, "fileExistsAtPath:isDirectory:", v4, 0);
  objc_release(v5);
  if ( (v6 & 1) == 0 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v12 = 0;
    v8 = -[NSFileManager createDirectoryAtPath:withIntermediateDirectories:attributes:error:](
           v7,
           "createDirectoryAtPath:withIntermediateDirectories:attributes:error:",
           v4,
           1,
           0,
           &v12);
    v9 = objc_retain(v12);
    objc_release(v7);
    if ( (v8 & 1) == 0 )
    {
      NSLog(&CFSTR("DLWLogger: Failed to create log directory at %@, error: %@").isa, v4, v9);
      -[DLWLogger setCurrentFileHandle:](self, "setCurrentFileHandle:", 0);
      -[DLWLogger setLogFilePath:](self, "setLogFilePath:", 0);
      objc_release(v9);
      goto LABEL_6;
    }
    objc_release(v9);
  }
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "stringByAppendingPathComponent:", v3));
  logFilePath = self->_logFilePath;
  self->_logFilePath = v10;
  objc_release(logFilePath);
  -[DLWLogger _setupFileHandle](self, "_setupFileHandle");
LABEL_6:
  objc_release(v4);
  objc_release(v3);
}
