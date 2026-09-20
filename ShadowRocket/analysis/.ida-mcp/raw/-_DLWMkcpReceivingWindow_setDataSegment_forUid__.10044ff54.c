// -[DLWMkcpReceivingWindow setDataSegment:forUid:] @ 0x10044ff54
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWMkcpReceivingWindow setDataSegment:forUid:](
        DLWMkcpReceivingWindow *self,
        SEL a2,
        id a3,
        unsigned int a4)
{
  __int64 v4; // x20
  id v6; // x19
  NSNumber *v7; // x20
  NSMutableDictionary *v8; // x23
  void *v9; // x22
  NSMutableDictionary *v10; // x21

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v4));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWindow cache](self, "cache"));
  v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", v7));
  objc_release(v9);
  objc_release(v8);
  if ( !v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWindow cache](self, "cache"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v10, "setObject:forKeyedSubscript:", v6, v7);
    objc_release(v10);
  }
  objc_release(v7);
  objc_release(v6);
  return v9 == 0;
}
