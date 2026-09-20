// -[DLWHTTP2MitmSession contextForActiveStreamId:] @ 0x1000f1478 size=0x94
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWHTTP2MitmSession contextForActiveStreamId:](DLWHTTP2MitmSession *self, SEL a2, int a3)
{
  __int64 v3; // x19
  void *v5; // x19
  NSMutableDictionary *v6; // x20
  NSNumber *v7; // x21

  v3 = *(_QWORD *)&a3;
  if ( -[DLWHTTP2MitmSession isClosed](self, "isClosed") )
  {
    v5 = 0;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts"));
    v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v3));
    v5 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", v7));
    objc_release(v7);
    objc_release(v6);
  }
  return objc_autoreleaseReturnValue(v5);
}