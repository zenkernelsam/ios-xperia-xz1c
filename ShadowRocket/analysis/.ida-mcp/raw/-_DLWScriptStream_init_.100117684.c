// -[DLWScriptStream init] @ 0x100117684
DLWScriptStream *__cdecl -[DLWScriptStream init](DLWScriptStream *self, SEL a2)
{
  DLWScriptStream *v2; // x19
  CFAbsoluteTime Current; // d0
  unsigned __int64 v4; // x2
  NSNumber *v5; // x0
  NSNumber *uuid; // x8
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWScriptStream;
  v2 = -[DLWScriptStream init](&v8, "init");
  if ( v2 )
  {
    Current = CFAbsoluteTimeGetCurrent();
    v2->_lastActive = Current;
    v2->_startTime = Current;
    do
      v4 = __ldxr((unsigned __int64 *)&qword_1008016A8);
    while ( __stxr(v4 + 1, (unsigned __int64 *)&qword_1008016A8) );
    v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithLongLong:](&OBJC_CLASS___NSNumber, "numberWithLongLong:"));
    uuid = v2->_uuid;
    v2->_uuid = v5;
    objc_release(uuid);
    v2->_allowScripting = 1;
  }
  return v2;
}
