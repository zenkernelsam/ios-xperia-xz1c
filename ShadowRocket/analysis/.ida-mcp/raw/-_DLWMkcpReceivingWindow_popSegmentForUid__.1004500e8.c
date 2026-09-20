// -[DLWMkcpReceivingWindow popSegmentForUid:] @ 0x1004500e8
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWMkcpReceivingWindow popSegmentForUid:](DLWMkcpReceivingWindow *self, SEL a2, unsigned int a3)
{
  NSNumber *v4; // x19
  NSMutableDictionary *v5; // x22
  void *v6; // x21
  NSMutableDictionary *v7; // x20

  v4 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", *(_QWORD *)&a3));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWindow cache](self, "cache"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWindow cache](self, "cache"));
    -[NSMutableDictionary removeObjectForKey:](v7, "removeObjectForKey:", v4);
    objc_release(v7);
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
