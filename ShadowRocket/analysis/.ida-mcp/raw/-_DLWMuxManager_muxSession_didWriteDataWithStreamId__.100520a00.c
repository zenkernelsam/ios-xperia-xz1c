// -[DLWMuxManager muxSession:didWriteDataWithStreamId:] @ 0x100520a00 size=0x88
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMuxManager muxSession:didWriteDataWithStreamId:](DLWMuxManager *self, SEL a2, id a3, unsigned int a4)
{
  void *v4; // x19
  __int64 v5; // x0

  if ( a3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(
           -[NSMutableDictionary objectForKeyedSubscript:](
             objc_retainAutoreleasedReturnValue(-[DLWMuxManager connections](self, "connections")),
             "objectForKeyedSubscript:",
             objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", *(_QWORD *)&a4))));
    v5 = sub_10000E16C(v4);
    sub_10000E1A0(v5);
    if ( v4 )
      objc_msgSend(v4, "resumeWriteData");
    objc_release(v4);
  }
}