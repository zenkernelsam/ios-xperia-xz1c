// -[DLWMkcpAckSegment putNumber:] @ 0x1004512c0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMkcpAckSegment putNumber:](DLWMkcpAckSegment *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x19
  NSMutableArray *v4; // x20
  NSNumber *v5; // x19

  v3 = *(_QWORD *)&a3;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckSegment numberList](self, "numberList"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v3));
  -[NSMutableArray addObject:](v4, "addObject:", v5);
  objc_release(v5);
  objc_release(v4);
}
