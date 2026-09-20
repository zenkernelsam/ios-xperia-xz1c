// -[DLWMkcpAckSegment isFull] @ 0x100451320
bool __cdecl -[DLWMkcpAckSegment isFull](DLWMkcpAckSegment *self, SEL a2)
{
  NSMutableArray *v2; // x19
  bool v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckSegment numberList](self, "numberList"));
  v3 = (unsigned __int64)-[NSMutableArray count](v2, "count") > 0x7F;
  objc_release(v2);
  return v3;
}
