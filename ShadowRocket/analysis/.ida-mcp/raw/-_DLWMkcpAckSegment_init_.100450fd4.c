// -[DLWMkcpAckSegment init] @ 0x100450fd4
DLWMkcpAckSegment *__cdecl -[DLWMkcpAckSegment init](DLWMkcpAckSegment *self, SEL a2)
{
  DLWMkcpAckSegment *v2; // x19
  NSMutableArray *v3; // x20
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWMkcpAckSegment;
  v2 = -[DLWMkcpAckSegment init](&v5, "init");
  if ( v2 )
  {
    v3 = +[NSMutableArray new](&OBJC_CLASS___NSMutableArray, "new");
    -[DLWMkcpAckSegment setNumberList:](v2, "setNumberList:", v3);
    objc_release(v3);
  }
  return v2;
}
