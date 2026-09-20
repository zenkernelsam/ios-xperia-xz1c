// -[DLWScriptStream sendScriptPendingData] @ 0x100118694
void __cdecl -[DLWScriptStream sendScriptPendingData](DLWScriptStream *self, SEL a2)
{
  NSMutableData *v3; // x20
  DLWLogger *v4; // x21
  NSNumber *v5; // x22
  NSMutableData *scriptData; // x0

  v3 = objc_retain(self->_scriptData);
  if ( v3 )
  {
    if ( byte_100804E10 == 1 )
    {
      v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](
        v4,
        "log:format:",
        3,
        CFSTR("stream <%@> script http request send script pending data %ld"),
        v5,
        -[NSMutableData length](v3, "length"));
      objc_release(v5);
      objc_release(v4);
    }
    scriptData = self->_scriptData;
    self->_scriptData = 0;
    objc_release(scriptData);
    -[DLWScriptStream writeRemoteWithData:](self, "writeRemoteWithData:", v3);
    -[DLWScriptStream resumeRemoteRead](self, "resumeRemoteRead");
  }
  objc_release(v3);
}
