// -[DLWMkcpAckSegment byteSize] @ 0x100451040
signed __int64 __cdecl -[DLWMkcpAckSegment byteSize](DLWMkcpAckSegment *self, SEL a2)
{
  NSMutableArray *v2; // x19
  __int64 v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckSegment numberList](self, "numberList"));
  v3 = 4LL * (_QWORD)-[NSMutableArray count](v2, "count");
  objc_release(v2);
  return v3 + 17;
}
