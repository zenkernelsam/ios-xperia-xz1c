// -[DLWMkcpAckList initWithConnection:] @ 0x10044ac68
DLWMkcpAckList *__cdecl -[DLWMkcpAckList initWithConnection:](DLWMkcpAckList *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMkcpAckList *v5; // x0
  DLWMkcpAckList *v6; // x20
  NSMutableArray *v7; // x21
  NSMutableArray *v8; // x21
  NSMutableArray *v9; // x21
  NSMutableArray *v10; // x21
  objc_super v12; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWMkcpAckList;
  v5 = -[DLWMkcpAckList init](&v12, "init");
  v6 = v5;
  if ( v5 )
  {
    -[DLWMkcpAckList setConnection:](v5, "setConnection:", v4);
    v7 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 16));
    -[DLWMkcpAckList setTimestamps:](v6, "setTimestamps:", v7);
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 16));
    -[DLWMkcpAckList setNumbers:](v6, "setNumbers:", v8);
    objc_release(v8);
    v9 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 16));
    -[DLWMkcpAckList setNextFlush:](v6, "setNextFlush:", v9);
    objc_release(v9);
    v10 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 16));
    -[DLWMkcpAckList setFlushCandidates:](v6, "setFlushCandidates:", v10);
    objc_release(v10);
  }
  objc_release(v4);
  return v6;
}
