// -[DLWVmessBackend drainStreamOutput:] @ 0x1000cee8c size=0x68
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWVmessBackend drainStreamOutput:](DLWVmessBackend *self, SEL a2, int a3)
{
  NSData *v3; // x19
  NSData *v4; // x0
  id v6; // [xsp+8h] [xbp-18h] BYREF

  v6 = 0;
  v3 = 0;
  if ( -[DLWVmessBackend drainStreamOutput:toData:](self, "drainStreamOutput:toData:", *(_QWORD *)&a3, &v6) )
  {
    if ( v6 )
      v4 = (NSData *)objc_retain(v6);
    else
      v4 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
    v3 = v4;
  }
  objc_release(v6);
  return objc_autoreleaseReturnValue(v3);
}