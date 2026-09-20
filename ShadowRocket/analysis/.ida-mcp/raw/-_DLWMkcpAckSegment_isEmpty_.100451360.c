// -[DLWMkcpAckSegment isEmpty] @ 0x100451360
bool __cdecl -[DLWMkcpAckSegment isEmpty](DLWMkcpAckSegment *self, SEL a2)
{
  NSMutableArray *v2; // x19
  bool v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckSegment numberList](self, "numberList"));
  v3 = -[NSMutableArray count](v2, "count") == 0;
  objc_release(v2);
  return v3;
}
