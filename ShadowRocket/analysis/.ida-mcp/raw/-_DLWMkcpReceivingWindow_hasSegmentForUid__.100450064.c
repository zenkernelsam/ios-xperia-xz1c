// -[DLWMkcpReceivingWindow hasSegmentForUid:] @ 0x100450064
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWMkcpReceivingWindow hasSegmentForUid:](DLWMkcpReceivingWindow *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x19
  NSMutableDictionary *v4; // x20
  NSNumber *v5; // x19
  void *v6; // x21

  v3 = *(_QWORD *)&a3;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWindow cache](self, "cache"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v3));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", v5));
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
  return v6 != 0;
}
