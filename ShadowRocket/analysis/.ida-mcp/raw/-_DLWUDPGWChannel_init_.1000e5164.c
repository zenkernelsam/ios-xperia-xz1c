// -[DLWUDPGWChannel init] @ 0x1000e5164
DLWUDPGWChannel *__cdecl -[DLWUDPGWChannel init](DLWUDPGWChannel *self, SEL a2)
{
  DLWUDPGWChannel *v2; // x0
  __int64 v3; // x1
  DLWUDPGWChannel *v4; // x19
  __int64 v5; // x0
  NSMutableIndexSet *streamIds; // x8
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWUDPGWChannel;
  v2 = -[DLWUDPGWChannel init](&v8, "init");
  v4 = v2;
  if ( v2 )
  {
    v2->_currentId = 0x7FFFFFFFFFFFFFFFLL;
    v5 = objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v3);
    streamIds = v4->_streamIds;
    v4->_streamIds = (NSMutableIndexSet *)v5;
    objc_release(streamIds);
  }
  return v4;
}
